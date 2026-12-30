#include "NoRomBinary.h"

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>

namespace nrtb {
namespace {
void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}
uint32_t checked32(uint64_t value) {
    require(value <= UINT32_MAX, "NRTB size/offset exceeds uint32");
    return static_cast<uint32_t>(value);
}
bool valid_system(System system) {
    return system == System::GBA || system == System::NDS;
}
bool valid_cpu(System system, Cpu cpu) {
    return cpu == Cpu::ARM7TDMI || (system == System::NDS && cpu == Cpu::ARM946ES);
}
uint32_t width(InstructionSize size) {
    switch (size) {
    case InstructionSize::Data: return 1;
    case InstructionSize::Thumb: return 2;
    case InstructionSize::Arm: return 4;
    }
    throw std::runtime_error("Invalid instruction size");
}
void range(uint64_t offset, uint64_t size, uint64_t limit) {
    require(offset <= limit && size <= limit - offset, "Range exceeds section boundary");
}
void put32(std::vector<uint8_t>& bytes, uint32_t value) {
    for (unsigned shift = 0; shift < 32; shift += 8)
        bytes.push_back(static_cast<uint8_t>(value >> shift));
}
uint32_t get32(const std::vector<uint8_t>& bytes, std::size_t offset) {
    range(offset, 4, bytes.size());
    uint32_t result = 0;
    for (unsigned i = 0; i < 4; ++i)
        result |= static_cast<uint32_t>(bytes[offset + i]) << (i * 8);
    return result;
}
void validate_cpu(System system, const CpuConfig& c) {
    require(valid_cpu(system, c.cpu), "Invalid system/CPU combination");
    const uint32_t alignment = (c.cpsr & 0x20) ? 2 : 4;
    require(c.entry_point % alignment == 0, "Entry point is not aligned for CPSR T bit");
    require(c.stack_pointer % 4 == 0, "Stack pointer must be word aligned");
}
void validate_mapping(const Binary& b, const MemoryMapping& m) {
    require(std::any_of(b.cpus.begin(), b.cpus.end(), [&](const CpuConfig& c) {
        return c.cpu == m.cpu;
    }), "Mapping refers to an unconfigured CPU");
    require(m.end_address > m.start_address, "Mapping must have a nonempty increasing address range");
    const auto w = width(m.instruction_size);
    require(m.start_address % w == 0 && m.end_address % w == 0 && m.payload_offset % w == 0,
            "Mapping address/offset is not instruction aligned");
    range(m.payload_offset, static_cast<uint64_t>(m.end_address) - m.start_address, b.payload.size());
}
} // namespace

Binary Binary::create(System target) {
    require(valid_system(target), "Invalid target system");
    Binary result;
    result.system = target;
    return result;
}

void Binary::add_cpu(const CpuConfig& config) {
    require(valid_system(system), "Invalid target system");
    validate_cpu(system, config);
    require(cpus.size() < (system == System::GBA ? 1u : 2u), "Too many CPU configurations");
    require(std::none_of(cpus.begin(), cpus.end(), [&](const CpuConfig& c) {
        return c.cpu == config.cpu;
    }), "Duplicate CPU configuration");
    cpus.push_back(config);
}

void Binary::add_mapping(const MemoryMapping& mapping) {
    validate_mapping(*this, mapping);
    require(mappings.size() < UINT32_MAX / kMappingRecordSize, "Too many mappings");
    mappings.push_back(mapping);
}

void Binary::allocate_payload(uint32_t size, InstructionSize fill) {
    require(size % width(fill) == 0, "Payload size is not instruction aligned");
    // Allocate first, so allocation failure preserves the previous payload.
    std::vector<uint8_t> replacement(size);
    payload.swap(replacement);
    fill_payload(0, size, fill);
}

void Binary::fill_payload(uint32_t offset, uint32_t size, InstructionSize fill) {
    const auto w = width(fill);
    require(offset % w == 0 && size % w == 0, "Fill range is not instruction aligned");
    range(offset, size, payload.size());
    const uint32_t value = fill == InstructionSize::Arm ? kArmNop :
                           fill == InstructionSize::Thumb ? kThumbNop : 0;
    for (uint64_t i = 0; i < size; ++i)
        payload[static_cast<std::size_t>(offset + i)] = static_cast<uint8_t>(value >> ((i % w) * 8));
}

void Binary::write16(uint32_t offset, uint16_t instruction) {
    require(offset % 2 == 0, "16-bit instruction offset must be aligned");
    range(offset, 2, payload.size());
    for (unsigned i = 0; i < 2; ++i) payload[offset + i] = static_cast<uint8_t>(instruction >> (8 * i));
}

void Binary::write32(uint32_t offset, uint32_t instruction) {
    require(offset % 4 == 0, "32-bit instruction offset must be aligned");
    range(offset, 4, payload.size());
    for (unsigned i = 0; i < 4; ++i) payload[offset + i] = static_cast<uint8_t>(instruction >> (8 * i));
}

void Binary::write_data(uint32_t offset, const std::vector<uint8_t>& data) {
    range(offset, data.size(), payload.size());
    // The only possible alias is payload itself, which can fit only at offset 0.
    if (&data != &payload) std::copy(data.begin(), data.end(), payload.begin() + offset);
}

Header Binary::header() const {
    Header h;
    h.system = system;
    h.cpu_count = checked32(cpus.size());
    h.mapping_count = checked32(mappings.size());
    h.payload_size = checked32(payload.size());
    h.cpu_offset = kHeaderSize;
    h.mapping_offset = checked32(uint64_t(h.cpu_offset) + uint64_t(h.cpu_count) * kCpuRecordSize);
    h.payload_offset = checked32(uint64_t(h.mapping_offset) + uint64_t(h.mapping_count) * kMappingRecordSize);
    h.file_size = checked32(uint64_t(h.payload_offset) + h.payload_size);
    return h;
}

void Binary::validate() const {
    require(valid_system(system), "Invalid target system");
    require(!cpus.empty() && cpus.size() <= (system == System::GBA ? 1u : 2u), "Invalid CPU count");
    for (std::size_t i = 0; i < cpus.size(); ++i) {
        validate_cpu(system, cpus[i]);
        for (std::size_t j = 0; j < i; ++j)
            require(cpus[i].cpu != cpus[j].cpu, "Duplicate CPU configuration");
    }
    (void)header();
    for (const auto& m : mappings) validate_mapping(*this, m);
}

std::vector<uint8_t> Binary::to_bytes() const {
    validate();
    const auto h = header();
    std::vector<uint8_t> bytes;
    bytes.reserve(h.file_size);
    bytes.insert(bytes.end(), kMagic.begin(), kMagic.end());
    for (auto value : {h.version, static_cast<uint32_t>(h.system), h.file_size,
                       h.cpu_count, h.cpu_offset, h.mapping_count, h.mapping_offset,
                       h.payload_offset, h.payload_size}) put32(bytes, value);
    for (const auto& c : cpus) {
        for (auto value : {static_cast<uint32_t>(c.cpu), uint32_t(c.enabled),
                           c.entry_point, c.stack_pointer, c.cpsr}) put32(bytes, value);
    }
    for (const auto& m : mappings) {
        for (auto value : {static_cast<uint32_t>(m.cpu), checked32(uint64_t(h.payload_offset) + m.payload_offset),
                           static_cast<uint32_t>(m.instruction_size), m.start_address, m.end_address})
            put32(bytes, value);
    }
    bytes.insert(bytes.end(), payload.begin(), payload.end());
    return bytes;
}

Binary Binary::from_bytes(const std::vector<uint8_t>& bytes) {
    require(bytes.size() >= kHeaderSize, "Truncated NRTB header");
    require(std::equal(kMagic.begin(), kMagic.end(), bytes.begin()), "Invalid NRTB magic");
    require(get32(bytes, 4) == kVersion, "Unsupported NRTB version");
    auto b = create(static_cast<System>(get32(bytes, 8)));
    const auto total = get32(bytes, 12), nc = get32(bytes, 16), co = get32(bytes, 20);
    const auto nm = get32(bytes, 24), mo = get32(bytes, 28);
    const auto po = get32(bytes, 32), ps = get32(bytes, 36);
    require(total == bytes.size(), "Declared file size differs from actual size");
    require(nc >= 1 && nc <= (b.system == System::GBA ? 1u : 2u), "Invalid CPU count");
    require(co % 4 == 0 && mo % 4 == 0 && po % 4 == 0, "Unaligned section offset");
    const uint64_t ce = uint64_t(co) + uint64_t(nc) * kCpuRecordSize;
    const uint64_t me = uint64_t(mo) + uint64_t(nm) * kMappingRecordSize;
    require(co >= kHeaderSize && ce <= mo && me <= po && uint64_t(po) + ps == total,
            "Overlapping, unordered, or out-of-bounds sections");
    for (uint32_t i = 0; i < nc; ++i) {
        const auto p = static_cast<std::size_t>(co + uint64_t(i) * kCpuRecordSize);
        const auto enabled = get32(bytes, p + 4);
        require(enabled <= 1, "Enabled flag must be 0 or 1");
        b.add_cpu({static_cast<Cpu>(get32(bytes, p)), enabled != 0, get32(bytes, p + 8),
                   get32(bytes, p + 12), get32(bytes, p + 16)});
    }
    b.payload.assign(bytes.begin() + po, bytes.end());
    for (uint32_t i = 0; i < nm; ++i) {
        const auto p = static_cast<std::size_t>(mo + uint64_t(i) * kMappingRecordSize);
        const auto absolute = get32(bytes, p + 4);
        require(absolute >= po, "Mapping file offset precedes payload");
        b.add_mapping({static_cast<Cpu>(get32(bytes, p)), absolute - po,
                       static_cast<InstructionSize>(get32(bytes, p + 8)),
                       get32(bytes, p + 12), get32(bytes, p + 16)});
    }
    b.validate();
    return b;
}

void Binary::write(const std::string& path) const {
    const auto bytes = to_bytes(); // Validate before opening/truncating the destination.
    require(bytes.size() <= static_cast<uint64_t>(std::numeric_limits<std::streamsize>::max()),
            "File too large for stream I/O");
    std::ofstream out(path, std::ios::binary);
    require(bool(out), "Cannot open NRTB output file");
    out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    out.close();
    require(bool(out), "Failed to write NRTB file");
}

Binary Binary::read(const std::string& path) {
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    require(bool(in), "Cannot open NRTB input file");
    const auto length = in.tellg();
    require(length >= 0 && static_cast<uint64_t>(length) <= UINT32_MAX, "Invalid NRTB file size");
    require(static_cast<uint64_t>(length) <= static_cast<uint64_t>(std::numeric_limits<std::streamsize>::max()),
            "File too large for stream I/O");
    std::vector<uint8_t> bytes(static_cast<std::size_t>(length));
    in.seekg(0);
    if (!bytes.empty()) in.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    require(bool(in), "Failed to read NRTB file");
    return from_bytes(bytes);
}

void Binary::validate_file(const std::string& path) { (void)read(path); }

std::vector<uint8_t> Binary::mapping_data(std::size_t index) const {
    validate();
    require(index < mappings.size(), "Mapping index out of bounds");
    const auto& m = mappings[index];
    const auto first = payload.begin() + m.payload_offset;
    return {first, first + (m.end_address - m.start_address)};
}

void Binary::print_info(std::ostream& out) const {
    validate();
    const auto h = header();
    std::ostringstream s; // Preserve the caller's stream formatting.
    s << "NRTB v" << h.version << " " << (system == System::GBA ? "GBA" : "NDS")
      << "\nFile size: " << h.file_size << "\nCPUs: " << h.cpu_count << " at " << h.cpu_offset
      << "\nMappings: " << h.mapping_count << " at " << h.mapping_offset
      << "\nPayload: " << h.payload_size << " bytes at " << h.payload_offset << '\n';
    for (const auto& c : cpus)
        s << "CPU " << (c.cpu == Cpu::ARM7TDMI ? "ARM7TDMI" : "ARM946E-S")
          << " enabled=" << c.enabled << std::hex << " entry=0x" << c.entry_point
          << " sp=0x" << c.stack_pointer << " cpsr=0x" << c.cpsr << std::dec << '\n';
    for (const auto& m : mappings)
        s << "Map CPU=" << static_cast<uint32_t>(m.cpu) << " file_offset=" << h.payload_offset + m.payload_offset
          << " bits=" << static_cast<uint32_t>(m.instruction_size) << std::hex
          << " [0x" << m.start_address << ", 0x" << m.end_address << ")" << std::dec << '\n';
    out << s.str();
}
} // namespace nrtb
