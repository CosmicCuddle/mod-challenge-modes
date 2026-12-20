#ifndef NAXXRAMAS_CHALLENGE_HARDCORE_RECOVERY_DIALOG_H
#define NAXXRAMAS_CHALLENGE_HARDCORE_RECOVERY_DIALOG_H

#include <cstdint>

namespace NaxxChallenge::HardcoreRecovery
{
// Reserved isolated preview identifiers; validate against installed custom
// menus before release. No authority to write a receipt or resurrect.
inline constexpr std::uint32_t MenuPrefix = 0xD6000000u;
inline constexpr std::uint32_t MenuMask = 0xFF000000u;
inline constexpr std::uint32_t MaxMenuSequence = 0x00FFFFFFu;
inline constexpr std::uint32_t ProceedOption = 0x48430000u;
inline constexpr std::uint32_t CancelOption = 0x48430001u;

constexpr bool IsRecoveryMenu(std::uint32_t id) { return (id & MenuMask) == MenuPrefix; }
constexpr bool IsReservedSelection(std::uint32_t id, std::uint32_t option)
{
    return IsRecoveryMenu(id) && (option == ProceedOption || option == CancelOption);
}

enum class DialogStage { Closed, Overview, Final };
enum class DialogResult { Ignored, Closed, ShowFinal, ConfirmedPreview };

class PreviewDialog
{
public:
    bool Open()
    {
        Close();
        return Advance(DialogStage::Overview);
    }
    void Close() { _stage = DialogStage::Closed; }
    [[nodiscard]] DialogStage Stage() const { return _stage; }
    [[nodiscard]] std::uint32_t MenuId() const
    {
        return _stage == DialogStage::Closed ? 0 : MenuPrefix | _sequence;
    }
    DialogResult Select(std::uint32_t menu, std::uint32_t option, bool contextValid, bool extraData)
    {
        if (!MenuId() || menu != MenuId())
            return DialogResult::Ignored;
        auto const stage = _stage;
        Close(); // Consume matching selection before any new menu or result.
        if (!contextValid || extraData || option != ProceedOption)
            return DialogResult::Closed;
        if (stage == DialogStage::Overview)
            return Advance(DialogStage::Final) ? DialogResult::ShowFinal : DialogResult::Closed;
        return DialogResult::ConfirmedPreview;
    }
private:
    bool Advance(DialogStage stage)
    {
        if (_sequence >= MaxMenuSequence)
            return false; // Never recycle a menu ID on this attachment.
        ++_sequence;
        _stage = stage;
        return true;
    }
    std::uint32_t _sequence = 0;
    DialogStage _stage = DialogStage::Closed;
};
}
#endif
