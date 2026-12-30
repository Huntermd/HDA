#ifndef NRTB_NO_ROM_BINARY_H
#define NRTB_NO_ROM_BINARY_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <string>
#include <vector>

namespace nrtb {

inline constexpr std::array<uint8_t, 4> kMagic{{'N', 'R', 'T', 'B'}};
inline constexpr uint32_t kVersion = 1;
inline constexpr uint32_t kHeaderSize = 40;
inline constexpr uint32_t kCpuRecordSize = 20;
inline constexpr uint32_t kMappingRecordSize = 20;
inline constexpr uint32_t kDefaultPayloadSize = 32 * 1024;
inline constexpr uint32_t kArmNop = 0xE1A00000;
inline constexpr uint16_t kThumbNop = 0x46C0;

enum class System : uint32_t { GBA = 1, NDS = 2 };
enum class Cpu : uint32_t { ARM7TDMI = 1, ARM946ES = 2 };
enum class InstructionSize : uint32_t { Data = 0, Thumb = 16, Arm = 32 };

// Informational convention only: R8 executed, R9 passed, R10 failed,
// R11 most recent failed test ID, R12 ExecutionStatus. No execution engine.
enum class ExecutionStatus : uint32_t {
    NotStarted = 0, Running = 1, Completed = 2, FatalFailure = 3
};

// These are host data structures, NOT packed wire structures.
struct Header {
    std::array<uint8_t, 4> magic = kMagic;
    uint32_t version = kVersion;
    System system = System::GBA;
    uint32_t file_size = 0;
    uint32_t cpu_count = 0;
    uint32_t cpu_offset = 0;
    uint32_t mapping_count = 0;
    uint32_t mapping_offset = 0;
    uint32_t payload_offset = 0;
    uint32_t payload_size = 0;
};

struct CpuConfig {
    Cpu cpu = Cpu::ARM7TDMI;
    bool enabled = true;
    uint32_t entry_point = 0;
    uint32_t stack_pointer = 0;
    uint32_t cpsr = 0x1F;
};

struct MemoryMapping {
    Cpu cpu = Cpu::ARM7TDMI;
    // Relative to payload in memory; encoded as an ABSOLUTE file offset.
    uint32_t payload_offset = 0;
    InstructionSize instruction_size = InstructionSize::Data;
    uint32_t start_address = 0;
    uint32_t end_address = 0; // Exclusive, must exceed start_address.
};

// Invalid input throws std::runtime_error. File I/O errors also throw.
// Public fields may be edited; validate/to_bytes/write recheck everything.
// An empty builder is intentionally incomplete until a CPU is added.
class Binary {
public:
    System system = System::GBA;
    std::vector<CpuConfig> cpus;
    std::vector<MemoryMapping> mappings;
    std::vector<uint8_t> payload;

    static Binary create(System system);
    void add_cpu(const CpuConfig& config);
    // Add CPUs and allocate payload before adding mappings.
    void add_mapping(const MemoryMapping& mapping);
    // Explicit sizes may be smaller than 32 KiB; Data fills with zero bytes.
    void allocate_payload(uint32_t size = kDefaultPayloadSize,
                          InstructionSize fill = InstructionSize::Arm);
    void fill_payload(uint32_t offset, uint32_t size, InstructionSize fill);
    void write16(uint32_t offset, uint16_t instruction);
    void write32(uint32_t offset, uint32_t instruction);
    void write_data(uint32_t offset, const std::vector<uint8_t>& data);

    Header header() const; // Canonical layout for the next serialization.
    void validate() const;
    std::vector<uint8_t> to_bytes() const;
    static Binary from_bytes(const std::vector<uint8_t>& bytes);
    void write(const std::string& path) const;
    static Binary read(const std::string& path);
    static void validate_file(const std::string& path);
    void print_info(std::ostream& out) const;
    std::vector<uint8_t> mapping_data(std::size_t index) const;
};

} // namespace nrtb
#endif
