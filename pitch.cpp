#include "pxt.h"
#include "DataStream.h"

namespace pitchDetector {

    class FrequencySink : public DataSink {
    public:
        DataSource& upstream;
        int currentHz;

        FrequencySink(DataSource& source) : upstream(source), currentHz(0) {
            upstream.connect(*this);
        }

        virtual int pullRequest() override {
            ManagedBuffer buf = upstream.pull();
            int len = buf.length() / 2;
            if (len < 16) return DEVICE_OK;

            int16_t* samples = (int16_t*)&buf[0];

            // 1. Find average (DC offset) and peak amplitude
            int32_t sum = 0;
            int16_t minVal = 32767;
            int16_t maxVal = -32768;

            for (int i = 0; i < len; i++) {
                int16_t s = samples[i];
                sum += s;
                if (s < minVal) minVal = s;
                if (s > maxVal) maxVal = s;
            }

            // Ignore background noise if sound is too quiet
            if ((maxVal - minVal) < 400) {
                currentHz = 0;
                return DEVICE_OK;
            }

            int16_t avg = sum / len;
            int crossings = 0;
            int firstCross = -1;
            int lastCross = -1;

            // 2. Count upward zero-crossings
            for (int i = 1; i < len; i++) {
                if (samples[i - 1] < avg && samples[i] >= avg) {
                    if (firstCross == -1) firstCross = i;
                    lastCross = i;
                    crossings++;
                }
            }

            // 3. Calculate frequency based on sample rate (approx 11000 Hz)
            if (crossings > 1 && lastCross > firstCross) {
                int cycles = crossings - 1;
                int span = lastCross - firstCross;
                float sampleRate = upstream.getSampleRate();
                if (sampleRate <= 0) sampleRate = 11000.0f;
                currentHz = (int)((cycles * sampleRate) / span);
            } else {
                currentHz = 0;
            }

            return DEVICE_OK;
        }
    };

    FrequencySink* sink = NULL;

    //%
    int getFrequencyCpp() {
        #if MICROBIT_CODAL
        if (sink == NULL) {
            // Connect to the V2 microphone splitter channel
            DataSource* micSource = uBit.audio.splitter->createChannel();
            sink = new FrequencySink(*micSource);
        }
        return sink->currentHz;
        #else
        return 0;
        #endif
    }
}
