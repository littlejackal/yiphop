#include <math.h>
#include <stddef.h>
#include <inttypes.h>
#include "AudioDataUtilities.h"

#include "mtAudioUtil.h"

#include <cmath>
#include <string.h>

// WAV data is little-endian; the samples made from it are in host order.
static inline int16_t readLe16(const uint8_t* p)
{
    return (int16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static inline float readLeFloat(const uint8_t* p)
{
    uint32_t bits = (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) |
                    ((uint32_t)p[3] << 24);
    float f;
    memcpy(&f, &bits, sizeof(f));
    return f;
}

static inline int16_t getInputSample(uint8_t* inputData,
                                     int sampleIdx,
                                     uint16_t sourceFormat,
                                     uint16_t sourceBitsPerSample,
                                     uint32_t bytesPerSample)
{
    switch (sourceFormat)
    {
        case wavFormatPCM:
            switch (sourceBitsPerSample)
            {
                case 8: return (((int16_t)inputData[sampleIdx * bytesPerSample]) - 128) << 8;
                case 16: return readLe16(&inputData[sampleIdx * bytesPerSample]);
                case 24:
                {
                    // to avoid unaligned access
                    uint8_t lowerByte = inputData[sampleIdx * bytesPerSample + 1];
                    uint8_t upperByte = inputData[sampleIdx * bytesPerSample + 2];

                    return (int16_t)((uint16_t)lowerByte | (uint16_t)upperByte << 8);
                }
                case 32: return readLe16(&inputData[sampleIdx * bytesPerSample] + 2);
                default: return 0; // unsupported format
            }
        case wavFormatFloat:
            return (int16_t)(readLeFloat(&inputData[sampleIdx * bytesPerSample]) * INT16_MAX);
        default: return 0; // unsupported format
    }
}

static inline void convertChannel(uint8_t* inputData,
                                  uint32_t inputSamples,
                                  uint32_t bytesPerSample,
                                  uint16_t sourceFormat,
                                  uint16_t sourceBitsPerSample,
                                  float sampleRateRatio,
                                  uint32_t outputSamples,
                                  int16_t* output)
{
    if (sampleRateRatio == 1.0f)
    {
        for (uint32_t outIdx = 0; outIdx < outputSamples; outIdx++)
        {
            output[outIdx] =
              getInputSample(inputData, outIdx, sourceFormat, sourceBitsPerSample, bytesPerSample);
        }
        return;
    }

    for (uint32_t outIdx = 0; outIdx < outputSamples; outIdx++)
    {
        float inPos = (float)outIdx * sampleRateRatio;
        uint32_t inIdx = floor(inPos);
        int16_t sample1 =
          getInputSample(inputData, inIdx, sourceFormat, sourceBitsPerSample, bytesPerSample);
        int16_t sample0 =
          inIdx > 0 ? getInputSample(
                        inputData, inIdx - 1, sourceFormat, sourceBitsPerSample, bytesPerSample)
                    : sample1;
        int16_t sample2 =
          inIdx + 1 < inputSamples
            ? getInputSample(
                inputData, inIdx + 1, sourceFormat, sourceBitsPerSample, bytesPerSample)
            : sample1;
        int16_t sample3 =
          inIdx + 2 < inputSamples
            ? getInputSample(
                inputData, inIdx + 2, sourceFormat, sourceBitsPerSample, bytesPerSample)
            : sample1;

        output[outIdx] = interpolateCubic(sample0, sample1, sample2, sample3, inPos - inIdx);
    }
}

// zwraca wielkosc w probkach
uint32_t convertAudioData(ConversionConfig& conversionConfig)
{
    uint32_t bytesPerSample =
      (conversionConfig.sourceBitsPerSample / 8) * conversionConfig.sourceChannelCount;

    if (conversionConfig.inputSize < bytesPerSample)
    {
        return 0;
    }

    if (conversionConfig.outPtrL == NULL)
    {
        return 0;
    }

    uint8_t* inputData = conversionConfig.inputData;
    uint32_t inputSamples = conversionConfig.inputSize / bytesPerSample;
    uint32_t outputSamples =
      inputSamples * conversionConfig.destSampleRate / conversionConfig.sourceSampleRate;

    if (conversionConfig.sourceSampleRate == conversionConfig.destSampleRate &&
        conversionConfig.sourceFormat == wavFormatPCM &&
        conversionConfig.sourceBitsPerSample == 16)
    {
        const uint8_t* src = inputData;
        int16_t* outL = conversionConfig.outPtrL;
        int16_t* outR = conversionConfig.outPtrR;

        if (conversionConfig.sourceChannelCount == 2)
        {
            if (outR != NULL && outR != outL)
            {
                for (uint32_t i = 0; i < outputSamples; i++)
                {
                    outL[i] = readLe16(src + 4 * i);
                    outR[i] = readLe16(src + 4 * i + 2);
                }
            }
            else if (outR == outL)
            {
                for (uint32_t i = 0; i < outputSamples; i++)
                {
                    outR[i] = readLe16(src + 4 * i + 2);
                }
            }
            else
            {
                for (uint32_t i = 0; i < outputSamples; i++)
                {
                    outL[i] = readLe16(src + 4 * i);
                }
            }
            return outputSamples;
        }
        else if (conversionConfig.sourceChannelCount == 1)
        {
            for (uint32_t i = 0; i < outputSamples; i++)
            {
                outL[i] = readLe16(src + 2 * i);
            }
            return outputSamples;
        }
    }

    float sampleRateRatio =
      (float)conversionConfig.sourceSampleRate / (float)conversionConfig.destSampleRate;

    if (conversionConfig.outPtrR != conversionConfig.outPtrL)
    {
        convertChannel(inputData,
                       inputSamples,
                       bytesPerSample,
                       conversionConfig.sourceFormat,
                       conversionConfig.sourceBitsPerSample,
                       sampleRateRatio,
                       outputSamples,
                       conversionConfig.outPtrL);
    }

    if (conversionConfig.outPtrR != NULL)
    {
        inputData = conversionConfig.inputData + conversionConfig.sourceBitsPerSample / 8;
        convertChannel(inputData,
                       inputSamples,
                       bytesPerSample,
                       conversionConfig.sourceFormat,
                       conversionConfig.sourceBitsPerSample,
                       sampleRateRatio,
                       outputSamples,
                       conversionConfig.outPtrR);
    }

    return outputSamples;
}

bool checkSampleValid(const strWavFileHeader& sampleHead)
{
    if ((sampleHead.waveId != WAVEID) ||
        ((sampleHead.numChannels != 1) && (sampleHead.numChannels != 2)) ||
        sampleHead.sampleRate == 0)
    {
        return false;
    }

    if (sampleHead.AudioFormat == wavFormatPCM)
    {
        switch (sampleHead.bitsPerSample)
        {
            case 8:
            case 16:
            case 24:
            case 32: return true;
            default: return false; // unsupported format
        }
    }
    else if (sampleHead.AudioFormat == wavFormatFloat)
    {
        switch (sampleHead.bitsPerSample)
        {
            case 32: return true;
            default: return false;
        }
    }

    return false;
}
