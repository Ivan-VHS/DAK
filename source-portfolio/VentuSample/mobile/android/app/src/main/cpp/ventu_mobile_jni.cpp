#include <jni.h>
#include "generator.hpp"
#include "ventu_mobile_service.hpp"
#include <iomanip>
#include <sstream>
#include <string>
#include <stdexcept

namespace {
std::string jsonEscape(const std::string& value) {
    std::ostringstream out;
    for (const unsigned char c : value) {
        if (c == 34u || c == 92u) out << '\\' << static_cast<char>(c);
        else if (c < 0x20u) out << ' ';
        else out << static_cast<char>(c);
    }
    return out.str();
}
bool parseStyle(const std::string& value, ventu::Style& style) {
    if (value == "HarlemDipTrap") style = ventu::Style::HarlemDipTrap;
    else if (value == "EastCoast") style = ventu::Style::EastCoast;
    else if (value == "BoomBap") style = ventu::Style::BoomBap;
    else if (value == "GUnit") style = ventu::Style::GUnit;
    else if (value == "BoomTrap") style = ventu::Style::BoomTrap;
    else if (value == "ModernTrap") style = ventu::Style::ModernTrap;
    else return false;
    return true;
}
}

extern "C" JNIEXPORT jstring JNICALL
Java_org_ivanvhs_ventusample_mobile_NativeRenderer_renderNative(
    JNIEnv* env, jobject, jstring styleValue, jint bpm, jint seed, jint bars, jstring outputValue) {
    const char* styleChars = env->GetStringUTFChars(styleValue, nullptr);
    const char* outputChars = env->GetStringUTFChars(outputValue, nullptr);
    if (!styleChars || !outputChars) {
        if (styleChars) env->ReleaseStringUTFChars(styleValue, styleChars);
        if (outputChars) env->ReleaseStringUTFChars(outputValue, outputChars);
        return env->NewStringUTF("{\"ok\":false,\"error\":\"JNI_STRING_FAILURE\"}");
    }
    std::string response;
    try {
        ventu::Parameters request;
        if (!parseStyle(styleChars, request.style)) throw std::invalid_argument("MOBILE_PROFILE_NOT_SUPPORTED");
        request.target = ventu::Target::FullLoop;
        request.bpm = bpm;
        request.seed = seed;
        request.bars = bars;
        request.variations = 1;
        request.sampleRate = ventu::mobile::MobileSampleRate;
        request.exportMidi = false;
        ventu::mobile::RenderReceipt receipt;
        std::string error;
        if (!ventu::mobile::renderOffline(request, std::filesystem::path(outputChars), receipt, error))
            throw std::runtime_error(error.empty() ? "MOBILE_RENDER_FAILED" : error);
        std::ostringstream json;
        json << std::setprecision(8) << "{\"ok\":true,\"path\":\"" << jsonEscape(receipt.wavPath.string())
             << "\",\"frames\":" << receipt.frames << ",\"sample_rate\":" << receipt.sampleRate
             << ",\"peak\":" << receipt.peak << ",\"rms\":" << receipt.rms
             << ",\"seed\":" << receipt.seed << ",\"bpm\":" << receipt.bpm
             << ",\"bars\":" << receipt.bars << "}";
        response = json.str();
    } catch (const std::exception& exception) {
        response = "{\"ok\":false,\"error\":\"" + jsonEscape(exception.what()) + "\"}";
    } catch (...) {
        response = "{\"ok\":false,\"error\":\"MOBILE_RENDER_UNKNOWN_FAILURE\"}";
    }
    env->ReleaseStringUTFChars(styleValue, styleChars);
    env->ReleaseStringUTFChars(outputValue, outputChars);
    return env->NewStringUTF(response.c_str());
}
