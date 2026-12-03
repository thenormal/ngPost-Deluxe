// unit test of Yenc: prints FAIL lines and returns the number of failures
// - the output decodes back to the data, with the CRC32 of the data
// - the yEnc rules: lines of 128 characters (129 with an escape at the end), no NUL / CR / LF / '=' unescaped,
//   no space or tab at the start or at the end of a line, no dot at the start of a line
// - every kernel the CPU can run (SSE2, SSSE3, AVX, AVX2, AVX-512...) gives exactly the same output
#include "Yenc.h"
#include "rapidyenc.h"
#include <cstdio>
#include <cstring>
#include <random>
#include <vector>
#include <string>

static int failures = 0;
static void check(bool cond, const std::string &what)
{
    if (!cond)
    {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

static quint32 refCrc32(const std::vector<char> &data)
{
    quint32 crc = 0xFFFFFFFF;
    for (char c : data)
    {
        crc ^= static_cast<uchar>(c);
        for (int k = 0; k < 8; ++k)
            crc = (crc >> 1) ^ (0xEDB88320 & (0 - (crc & 1)));
    }
    return crc ^ 0xFFFFFFFF;
}

// checks the rules of the yEnc lines and decodes; returns an empty string when all is right
static std::string checkAndDecode(const uchar *enc, size_t size, std::vector<char> &out)
{
    out.clear();
    size_t start = 0;
    bool escape = false;
    for (size_t i = 0; i <= size; ++i)
    {
        if (i == size || enc[i] == '\r')
        {
            if (i < size && (i + 1 >= size || enc[i + 1] != '\n'))
                return "CR without LF";
            size_t len = i - start;
            if (len)
            {
                uchar first = enc[start], last = enc[i - 1];
                if (first == ' ' || first == '\t' || first == '.')
                    return "space, tab or dot at the start of a line";
                if (last == ' ' || last == '\t')
                    return "space or tab at the end of a line";
                if (len > Yenc::LINE_SIZE + 1)
                    return "line too long";
                if (i < size && len < Yenc::LINE_SIZE)
                    return "line too short";
            }
            if (escape)
                return "escape at the end of a line";
            start = i + 2;
            ++i;
            continue;
        }
        uchar c = enc[i];
        if (c == 0 || c == '\n')
            return "NUL or LF in the data";
        if (c == '=' && !escape)
        {
            escape = true;
            continue;
        }
        if (escape)
        {
            c = static_cast<uchar>(c - 64);
            escape = false;
        }
        out.push_back(static_cast<char>(c - 42));
    }
    if (escape)
        return "escape at the end of the data";
    return std::string();
}

// internal functions of rapidyenc: select one kernel (an empty function when it is not built)
namespace RapidYenc {
void encoder_sse2_init();
void encoder_ssse3_init();
void encoder_avx_init();
void encoder_avx2_init();
void encoder_vbmi2_init();
}

int main()
{
    std::printf("kernels: %s\n", Yenc::kernels().toLatin1().constData());

    // sizes: tiny, around one line, around the SIMD blocks, a usual Article and a big one
    std::vector<size_t> sizes = {1, 2, 3, 63, 64, 65, 126, 127, 128, 129, 130, 255, 256, 257, 1000, 4096, 65536, 716800, 1048577};
    std::mt19937 rnd(20261203);
    for (int i = 0; i < 300; ++i)
        sizes.push_back(1 + rnd() % 20000);

    // data: random, then mostly the bytes that become special characters (NUL, CR, LF, '=', TAB, space, dot)
    const char specials[] = {static_cast<char>(0xD6), static_cast<char>(0xE0), static_cast<char>(0xE3), static_cast<char>(0x13),
                             static_cast<char>(0xDF), static_cast<char>(0xF6), static_cast<char>(0x04), 'a'};

    std::vector<std::vector<uchar>> reference; // output of the selected kernel, for the comparison of the kernels
    std::vector<std::vector<char>>  inputs;
    for (size_t s = 0; s < sizes.size(); ++s)
    {
        for (int mode = 0; mode < 3; ++mode)
        {
            std::vector<char> data(sizes[s]);
            for (char &c : data)
                c = mode == 0 ? static_cast<char>(rnd())
                  : mode == 1 ? specials[rnd() % 8]
                              : static_cast<char>(rnd() % 4 ? 0xD6 : 0xDF);

            std::vector<uchar> enc(static_cast<size_t>(Yenc::maxEncodedSize(static_cast<qint64>(data.size()))));
            quint32 crc = 0;
            qint64 size = Yenc::encode(data.data(), static_cast<qint64>(data.size()), enc.data(), crc);
            std::string label = "size " + std::to_string(data.size()) + " mode " + std::to_string(mode);
            check(size >= 1 && static_cast<size_t>(size) <= enc.size(), label + ": size out of the buffer");
            check(enc[static_cast<size_t>(size) - 1] == '\0', label + ": no final NUL");
            check(std::strlen(reinterpret_cast<char *>(enc.data())) == static_cast<size_t>(size) - 1, label + ": NUL inside the output");
            check(crc == refCrc32(data), label + ": wrong CRC32");
            check(Yenc::crc32(data.data(), static_cast<qint64>(data.size())) == crc, label + ": crc32() differs");

            std::vector<char> decoded;
            std::string err = checkAndDecode(enc.data(), static_cast<size_t>(size) - 1, decoded);
            check(err.empty(), label + ": " + err);
            check(decoded == data, label + ": decoded data differs");

            enc.resize(static_cast<size_t>(size));
            reference.push_back(enc);
            inputs.push_back(data);
        }
    }

    // every kernel this CPU can run must give the same bytes as the one selected at start
    struct Kernel { const char *name; void (*init)(); int level; };
    const Kernel kernels[] = {
#if defined(__x86_64__) || defined(__i386__) || defined(_M_X64) || defined(_M_IX86)
        {"SSE2", RapidYenc::encoder_sse2_init, RYKERN_SSE2},
        {"SSSE3", RapidYenc::encoder_ssse3_init, RYKERN_SSSE3},
        {"AVX", RapidYenc::encoder_avx_init, RYKERN_AVX},
        {"AVX2", RapidYenc::encoder_avx2_init, RYKERN_AVX2},
        {"AVX-512 VBMI2", RapidYenc::encoder_vbmi2_init, RYKERN_VBMI2},
#endif
        {nullptr, nullptr, 0}
    };
    const int best = rapidyenc_encode_kernel();
    for (const Kernel *k = kernels; k->name; ++k)
    {
        if (k->level > best)
            continue; // the CPU can't run it
        k->init();
        int differs = 0;
        for (size_t i = 0; i < inputs.size(); ++i)
        {
            std::vector<uchar> enc(static_cast<size_t>(Yenc::maxEncodedSize(static_cast<qint64>(inputs[i].size()))));
            quint32 crc = 0;
            qint64 size = Yenc::encode(inputs[i].data(), static_cast<qint64>(inputs[i].size()), enc.data(), crc);
            enc.resize(static_cast<size_t>(size));
            if (enc != reference[i])
                ++differs;
        }
        std::printf("kernel %s: %d outputs differ\n", k->name, differs);
        check(differs == 0, std::string("kernel ") + k->name + " differs from the selected kernel");
    }

    std::printf("%d failure(s)\n", failures);
    return failures;
}
