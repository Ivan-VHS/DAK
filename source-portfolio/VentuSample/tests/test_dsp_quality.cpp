#include "generator.hpp"
#include "poly_blep_oscillator.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <string>
#include <vector>

namespace {
void require(bool condition, const char* message) {
    if (!condition) { std::cerr << message << '\n'; std::exit(1); }
}
std::uint16_t read16(const std::vector<unsigned char>& bytes, std::size_t offset) {
    return static_cast<std::uint16_t>(bytes[offset]) |
        static_cast<std::uint16_t>(static_cast<std::uint16_t>(bytes[offset + 1u]) << 8u);
}
std::vector<unsigned char> readBytes(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    require(static_cast<bool>(input), "fixture should open for reading");
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}
double projectedAmplitude(const std::vector<double>& samples, double frequency, double rate) {
    double real = 0.0, imaginary = 0.0;
    for (std::size_t i=0u; i<samples.size(); ++i) {
        const double phase=2.0*3.14159265358979323846*frequency*static_cast<double>(i)/rate;
        real += samples[i]*std::cos(phase);
        imaginary -= samples[i]*std::sin(phase);
    }
    return 2.0*std::hypot(real,imaginary)/static_cast<double>(samples.size());
}

void testPcm16QuantizationRemainsCompatible() {
    const auto directory = std::filesystem::temp_directory_path() / "ventusample-pcm16-compat-tests";
    std::error_code filesystemError;
    std::filesystem::remove_all(directory, filesystemError);
    filesystemError.clear();
    std::filesystem::create_directories(directory, filesystemError);
    require(!filesystemError, "PCM16 compatibility directory should be created");

    ventu::AudioBuffer audio;
    audio.sampleRate = 44100;
    audio.channels = 2;
    audio.samples = {0.12345F, -0.23456F, 0.75F, -0.75F, 0.00008F, -0.00008F, 1.0F, -1.0F};

    std::string error;
    const auto path = directory / "legacy-default.wav";
    require(ventu::writeWave(path, audio, error), "default PCM16 export should succeed");
    const auto bytes = readBytes(path);
    require(read16(bytes, 20u) == 1u && read16(bytes, 34u) == 16u,
            "default format must remain PCM16");

    for (std::size_t i = 0u; i < audio.samples.size(); ++i) {
        const double clipped = std::clamp(static_cast<double>(audio.samples[i]), -1.0, 1.0);
        const auto expected = static_cast<std::int32_t>(
            std::clamp(std::lrint(clipped * 32767.0), -32768l, 32767l));
        const std::uint16_t raw = read16(bytes, 44u + i * 2u);
        const std::int32_t actual = raw >= 0x8000u
            ? static_cast<std::int32_t>(raw) - 0x10000
            : static_cast<std::int32_t>(raw);
        require(actual == expected, "default PCM16 quantization must retain legacy sample values");
    }

    std::filesystem::remove_all(directory, filesystemError);
}

void testPolyBlepSuppressesFoldedHarmonics() {
    constexpr double rate=48000.0, frequency=9600.0, alias=19200.0;
    constexpr std::size_t count=4800u;
    ventu::PolyBlepOscillator oscillator(rate);
    std::vector<double> corrected, naive;
    corrected.reserve(count); naive.reserve(count);
    double phase=0.0;
    for(std::size_t i=0u;i<count;++i) {
        corrected.push_back(oscillator.nextSample(frequency,ventu::OscillatorWaveform::Saw));
        naive.push_back(2.0*phase-1.0);
        phase += frequency/rate;
        if(phase>=1.0) phase-=1.0;
    }
    const double rawAlias=projectedAmplitude(naive,alias,rate);
    const double blepAlias=projectedAmplitude(corrected,alias,rate);
    require(rawAlias>0.1,"naive saw should expose the selected alias component");
    require(blepAlias<rawAlias*0.5,"PolyBLEP saw should reduce the folded third harmonic");
}
void testOscillatorResetAndBounds() {
    ventu::PolyBlepOscillator oscillator(48000.0);
    std::array<double,64> first{}, repeated{};
    oscillator.reset(0.25);
    for(double& value:first) {
        value=oscillator.nextSample(440.0,ventu::OscillatorWaveform::Square,0.4);
        require(std::isfinite(value)&&std::abs(value)<=1.1,"oscillator output should be finite and bounded");
    }
    oscillator.reset(0.25);
    for(double& value:repeated)
        value=oscillator.nextSample(440.0,ventu::OscillatorWaveform::Square,0.4);
    require(first==repeated,"reset must reproduce the same oscillator sequence");
    require(oscillator.nextSample(24000.0,ventu::OscillatorWaveform::Saw)==0.0,
            "frequency outside the safe band must be rejected");
    require(oscillator.nextSample(std::numeric_limits<double>::quiet_NaN(),
            ventu::OscillatorWaveform::Saw)==0.0,"non-finite frequency must be rejected");
}
void testPcm24RoundTrip() {
    const auto dir=std::filesystem::temp_directory_path()/"ventusample-pcm24-tests";
    std::error_code ec; std::filesystem::remove_all(dir,ec); ec.clear();
    std::filesystem::create_directories(dir,ec); require(!ec,"PCM24 test directory should exist");
    ventu::AudioBuffer audio; audio.sampleRate=48000; audio.channels=2;
    audio.samples={-1.0F,1.0F,-0.75F,0.625F,0.125F,-0.125F,0.0F,0.000001F};
    ventu::WavExportOptions options; options.sampleFormat=ventu::WavSampleFormat::Pcm24;
    std::string error; const auto path=dir/"pcm24.wav";
    require(ventu::writeWave(path,audio,error,options),"PCM24 export should succeed");
    const auto bytes=readBytes(path);
    require(bytes.size()==44u+audio.samples.size()*3u,"PCM24 should use three bytes per sample");
    require(read16(bytes,20u)==1u&&read16(bytes,34u)==24u,"PCM24 format header should be valid");
    const auto decoded=ventu::loadWave(path,error);
    require(error.empty()&&decoded.samples.size()==audio.samples.size(),"PCM24 should round-trip");
    for(std::size_t i=0u;i<audio.samples.size();++i)
        require(std::abs(static_cast<double>(decoded.samples[i])-audio.samples[i])<1.5/8388608.0,
                "PCM24 error should remain within one quantization step");
    options.tpdfDither=true; options.ditherSeed=0x2468ACE0u;
    require(ventu::writeWave(dir/"a.wav",audio,error,options),"seeded PCM24 export A");
    require(ventu::writeWave(dir/"b.wav",audio,error,options),"seeded PCM24 export B");
    require(readBytes(dir/"a.wav")==readBytes(dir/"b.wav"),"same dither seed must be deterministic");
    ++options.ditherSeed;
    require(ventu::writeWave(dir/"c.wav",audio,error,options),"alternate PCM24 seed export");
    require(readBytes(dir/"a.wav")!=readBytes(dir/"c.wav"),"different dither seeds should differ");
    std::filesystem::remove_all(dir,ec);
}
void testFloat32RoundTripPreservesHeadroom() {
    const auto dir=std::filesystem::temp_directory_path()/"ventusample-float32-tests";
    std::error_code ec; std::filesystem::remove_all(dir,ec); ec.clear();
    std::filesystem::create_directories(dir,ec); require(!ec,"Float32 test directory should exist");
    ventu::AudioBuffer audio; audio.sampleRate=96000; audio.channels=2;
    audio.samples={-1.25F,1.20F,0.5F,-0.5F,0.000001F,-0.000001F,0.0F,0.25F};
    ventu::WavExportOptions options; options.sampleFormat=ventu::WavSampleFormat::Float32;
    std::string error; const auto path=dir/"float32.wav";
    require(ventu::writeWave(path,audio,error,options),"Float32 export should succeed");
    const auto bytes=readBytes(path);
    require(read16(bytes,20u)==3u&&read16(bytes,34u)==32u,"Float32 format header should be valid");
    require(bytes.size()==56u+audio.samples.size()*4u,"Float32 WAV should include its fact chunk");
    require(bytes[36u]=='f'&&bytes[37u]=='a'&&bytes[38u]=='c'&&bytes[39u]=='t'&&
            read16(bytes,40u)==4u,"Float32 WAV should include a four-byte fact chunk");
    const auto decoded=ventu::loadWave(path,error);
    require(error.empty()&&decoded.samples==audio.samples,"Float32 samples should round-trip exactly");
    require(decoded.samples[0]<-1.0F&&decoded.samples[1]>1.0F,"Float32 should preserve headroom");
    options.tpdfDither=true;
    require(!ventu::writeWave(dir/"invalid.wav",audio,error,options),
            "TPDF dither should be rejected for float output");
    std::filesystem::remove_all(dir,ec);
}
void testRiffDeclaredBoundaryIsEnforced() {
    const auto dir=std::filesystem::temp_directory_path()/"ventusample-riff-boundary-tests";
    std::error_code ec; std::filesystem::remove_all(dir,ec); ec.clear();
    std::filesystem::create_directories(dir,ec); require(!ec,"RIFF test directory should exist");
    ventu::AudioBuffer audio; audio.sampleRate=48000; audio.channels=2;
    audio.samples.assign(16u,0.125F);
    std::string error; const auto valid=dir/"valid.wav";
    require(ventu::writeWave(valid,audio,error),"RIFF test fixture should write");
    auto bytes=readBytes(valid); require(bytes.size()>44u,"RIFF fixture should contain data");
    bytes[4]=36u; bytes[5]=0u; bytes[6]=0u; bytes[7]=0u;
    const auto invalid=dir/"outside-container.wav";
    { std::ofstream out(invalid,std::ios::binary|std::ios::trunc);
      out.write(reinterpret_cast<const char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));
      require(static_cast<bool>(out),"malformed RIFF fixture should write"); }
    const auto decoded=ventu::loadWave(invalid,error);
    require(!error.empty()&&decoded.samples.empty(),"chunks outside the declared RIFF extent must fail");
    std::filesystem::remove_all(dir,ec);
}
}
int main() {
    testPcm16QuantizationRemainsCompatible();
    testPolyBlepSuppressesFoldedHarmonics();
    testOscillatorResetAndBounds();
    testPcm24RoundTrip();
    testFloat32RoundTripPreservesHeadroom();
    testRiffDeclaredBoundaryIsEnforced();
    std::cout<<"VentuSample DSP quality tests passed.\n";
    return 0;
}
