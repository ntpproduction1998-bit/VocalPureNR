#pragma once

#include <juce_core/juce_core.h>

namespace vocalpure
{

struct UIStrings
{
    juce::String subtitle;
    juce::String statusActive;
    juce::String statusBypassed;
    juce::String statusOff;
    juce::String statusLearning;
    juce::String statusProfileReady;

    juce::String btnPower;
    juce::String btnBypass;
    juce::String btnCopyAB;
    juce::String btnUndo;
    juce::String btnRedo;
    juce::String btnReset;
    juce::String btnSavePreset;
    juce::String btnLoadPreset;

    juce::String secDetection;
    juce::String secVocalCore;
    juce::String secCleanupOut;

    juce::String lblNoiseReduction;
    juce::String lblVocalProtection;
    juce::String lblSensitivity;
    juce::String lblAdaptiveMode;
    juce::String lblLearnNoise;
    juce::String lblClearNoise;
    juce::String lblLowCleanup;
    juce::String lblHighCleanup;
    juce::String lblBreathPreservation;
    juce::String lblArtifactControl;
    juce::String lblMix;
    juce::String lblGainComp;

    juce::String tipNoiseReduction;
    juce::String tipVocalProtection;
    juce::String tipSensitivity;
    juce::String tipAdaptiveMode;
    juce::String tipLearnNoise;
    juce::String tipLowCleanup;
    juce::String tipHighCleanup;
    juce::String tipBreathPreservation;
    juce::String tipArtifactControl;
    juce::String tipMix;
    juce::String tipGainComp;

    juce::String legendBefore;
    juce::String legendAfter;
    juce::String legendNoiseFloor;
    juce::String meterIn;
    juce::String meterNr;
    juce::String meterOut;

    juce::String presetNames[7];
};

inline UIStrings getLocalizedStrings(bool vietnamese)
{
    UIStrings s;
    if (vietnamese)
    {
        s.subtitle           = L"BỘ LỌC TẠP ÂM VOCAL CHUYÊN NGHIỆP • BẢO TOÀN ÂM SẮC TỰ NHIÊN";
        s.statusActive       = L"ĐANG HOẠT ĐỘNG";
        s.statusBypassed     = L"ĐANG BYPASS (ÂM GỐC)";
        s.statusOff          = L"ĐÃ TẮT PLUGIN";
        s.statusLearning     = L"ĐANG HỌC MẪU TIẾNG ỒN...";
        s.statusProfileReady = L"ĐÃ LƯU MẪU NOISE NỀN";

        s.btnPower           = L"BẬT/TẮT";
        s.btnBypass          = L"SO SÁNH GỐC";
        s.btnCopyAB          = L"CHÉP A↔B";
        s.btnUndo            = L"HOÀN TÁC";
        s.btnRedo            = L"LÀM LẠI";
        s.btnReset           = L"MẶC ĐỊNH";
        s.btnSavePreset      = L"LƯU";
        s.btnLoadPreset      = L"MỞ";

        s.secDetection       = L"NHẬN DIỆN TẠP ÂM";
        s.secVocalCore       = L"XỬ LÝ & BẢO TOÀN VOCAL";
        s.secCleanupOut      = L"LÀM SẠCH DẢI TẦN & ĐẦU RA";

        s.lblNoiseReduction     = L"Giảm Tạp Âm";
        s.lblVocalProtection    = L"Bảo Vệ Vocal";
        s.lblSensitivity        = L"Độ Nhạy Noise";
        s.lblAdaptiveMode       = L"Thích Ứng Tự Động";
        s.lblLearnNoise         = L"Học Mẫu Ồn";
        s.lblClearNoise         = L"Xóa Mẫu";
        s.lblLowCleanup         = L"Lọc Ù Tần Thấp";
        s.lblHighCleanup        = L"Lọc Xì Tần Cao";
        s.lblBreathPreservation = L"Giữ Hơi Thở";
        s.lblArtifactControl    = L"Chống Méo / Tạo Tạp";
        s.lblMix                = L"Hòa Trộn (Mix)";
        s.lblGainComp           = L"Bù Âm Lượng";

        s.tipNoiseReduction     = L"Cường độ giảm nhiễu nền tổng thể.";
        s.tipVocalProtection    = L"Bảo vệ hài âm, formant và phụ âm S, T, F, Ch, Sh của ca sĩ.";
        s.tipSensitivity        = L"Ngưỡng nhạy phát hiện tạp âm và tiếng nói chuyện lọt mic.";
        s.tipAdaptiveMode       = L"Tự động theo dõi sự thay đổi của tiếng ồn môi trường theo thời gian thực.";
        s.tipLearnNoise         = L"Bật trong đoạn chỉ có tiếng ồn nền để học chính xác phổ tạp âm.";
        s.tipLowCleanup         = L"Loại bỏ tiếng ù điện 50Hz/60Hz, tiếng gió và rung trầm dưới 115Hz.";
        s.tipHighCleanup        = L"Triệt tiêu tiếng xì (hiss) của micro và preamp ở dải tần cao.";
        s.tipBreathPreservation = L"Giữ trọn hơi thở tự nhiên giữa các câu hát, không cắt cụt.";
        s.tipArtifactControl    = L"Làm mượt phổ & đuôi reverb, ngăn âm thanh kim loại hoặc gợn nước.";
        s.tipMix                = L"Tỷ lệ hòa trộn đồng pha giữa tín hiệu đã lọc và tín hiệu gốc.";
        s.tipGainComp           = L"Tự động cân bằng lại độ lớn cảm nhận sau khi loại bỏ tạp âm.";

        s.legendBefore          = L"Trước xử lý (Gốc)";
        s.legendAfter           = L"Sau xử lý (Vocal sạch)";
        s.legendNoiseFloor      = L"Ngưỡng tạp âm";
        s.meterIn               = L"VÀO";
        s.meterNr               = L"GIẢM ỒN";
        s.meterOut              = L"RA";

        s.presetNames[0] = L"Gentle Vocal Cleanup (Lọc nhẹ mặc định)";
        s.presetNames[1] = L"Studio Vocal (Vocal phòng thu)";
        s.presetNames[2] = L"Heavy Noise Cleanup (Môi trường nhiều ồn)";
        s.presetNames[3] = L"Hiss Removal (Khử tiếng xì)";
        s.presetNames[4] = L"Hum Removal (Khử tiếng ù điện 50/60Hz)";
        s.presetNames[5] = L"Breath Friendly (Ưu tiên giữ hơi thở)";
        s.presetNames[6] = L"Transparent Mode (Tự nhiên tối đa)";
    }
    else
    {
        s.subtitle           = "TRANSPARENT STUDIO VOCAL NOISE REDUCTION ENGINE";
        s.statusActive       = "ACTIVE";
        s.statusBypassed     = "BYPASSED (RAW)";
        s.statusOff          = "PLUGIN OFF";
        s.statusLearning     = "LEARNING NOISE PROFILE...";
        s.statusProfileReady = "NOISE PROFILE CAPTURED";

        s.btnPower           = "ON/OFF";
        s.btnBypass          = "BYPASS";
        s.btnCopyAB          = "COPY A↔B";
        s.btnUndo            = "UNDO";
        s.btnRedo            = "REDO";
        s.btnReset           = "RESET";
        s.btnSavePreset      = "SAVE";
        s.btnLoadPreset      = "LOAD";

        s.secDetection       = "NOISE DETECTION";
        s.secVocalCore       = "VOCAL PROTECTION & CORE";
        s.secCleanupOut      = "SPECTRAL CLEANUP & OUTPUT";

        s.lblNoiseReduction     = "Noise Reduction";
        s.lblVocalProtection    = "Vocal Protection";
        s.lblSensitivity        = "Sensitivity";
        s.lblAdaptiveMode       = "Adaptive Mode";
        s.lblLearnNoise         = "Learn Noise";
        s.lblClearNoise         = "Clear";
        s.lblLowCleanup         = "Low Freq Cleanup";
        s.lblHighCleanup        = "High Freq Cleanup";
        s.lblBreathPreservation = "Breath Preservation";
        s.lblArtifactControl    = "Artifact Control";
        s.lblMix                = "Mix";
        s.lblGainComp           = "Gain Comp";

        s.tipNoiseReduction     = "Overall background noise attenuation depth.";
        s.tipVocalProtection    = "Protects vocal harmonics, formants, and S/T/F/Ch/Sh consonants.";
        s.tipSensitivity        = "Detection sensitivity for ambient noise and instrument/speech bleed.";
        s.tipAdaptiveMode       = "Continuously adapts to changing room tone and background noise.";
        s.tipLearnNoise         = "Enable during a noise-only pause to capture an exact noise fingerprint.";
        s.tipLowCleanup         = "Removes 50Hz/60Hz electrical hum, wind, and sub-vocal rumble.";
        s.tipHighCleanup        = "Targets microphone and preamp high-frequency hiss.";
        s.tipBreathPreservation = "Preserves natural singer breaths between phrases without gating.";
        s.tipArtifactControl    = "Smooths spectral gain and reverb tails to prevent watery/metallic artifacts.";
        s.tipMix                = "Phase-aligned blend between processed and dry vocal signals.";
        s.tipGainComp           = "Gently restores perceived loudness after removing low-end rumble/noise.";

        s.legendBefore          = "Before (Input)";
        s.legendAfter           = "After (Clean Vocal)";
        s.legendNoiseFloor      = "Noise Threshold";
        s.meterIn               = "IN";
        s.meterNr               = "NR";
        s.meterOut              = "OUT";

        s.presetNames[0] = "Gentle Vocal Cleanup";
        s.presetNames[1] = "Studio Vocal";
        s.presetNames[2] = "Heavy Noise Cleanup";
        s.presetNames[3] = "Hiss Removal";
        s.presetNames[4] = "Hum Removal";
        s.presetNames[5] = "Breath Friendly";
        s.presetNames[6] = "Transparent Mode";
    }
    return s;
}

} // namespace vocalpure