#pragma once
#include <cstdint>
#include <cstddef>
namespace minidayz::items {
enum class SourceMedicalAction : std::uint8_t { stop_bleeding, stop_infection };
struct SourceMedicalRule { std::uint16_t item_id; SourceMedicalAction action; float seconds; std::uint64_t event_uid; };
inline constexpr std::size_t kSourceMedicalRuleCount = 4;
inline constexpr SourceMedicalRule kSourceMedicalRules[] = {
    {18, SourceMedicalAction::stop_bleeding, 2.0f, 9313426168084632ULL},
    {26, SourceMedicalAction::stop_bleeding, 5.0f, 8412413328012037ULL},
    {46, SourceMedicalAction::stop_infection, 3.0f, 2685722908167941ULL},
    {118, SourceMedicalAction::stop_bleeding, 0.1f, 714293324370001ULL},
};
} // namespace minidayz::items
