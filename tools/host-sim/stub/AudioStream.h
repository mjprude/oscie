// Host stand-in for AudioStream: blocks are heap-allocated and refcounted, and the test wires
// outputs to inputs by hand each block, in the same order the Teensy graph updates.
#pragma once
#include <cstdint>
#include <cstring>
#define AUDIO_BLOCK_SAMPLES 128
#define AUDIO_SAMPLE_RATE_EXACT 44100.0f
#define AUDIO_SAMPLE_RATE AUDIO_SAMPLE_RATE_EXACT
typedef struct audio_block_struct {
	uint8_t ref_count;
	uint8_t reserved1;
	uint16_t memory_pool_index;
	int16_t data[AUDIO_BLOCK_SAMPLES];
} audio_block_t;

class AudioStream {
public:
	AudioStream(unsigned char ninput, audio_block_t **iqueue) : num_inputs(ninput), inputQueue(iqueue) {
		for (int i = 0; i < ninput; i++) iqueue[i] = nullptr;
	}
	virtual ~AudioStream() {}
	virtual void update() = 0;
	audio_block_t *out[4] = {};
	unsigned char num_inputs;
	audio_block_t **inputQueue;
	static audio_block_t *allocate() { audio_block_t *b = new audio_block_t(); b->ref_count = 1; return b; }
	static void release(audio_block_t *b) { if (--b->ref_count == 0) delete b; }
protected:
	void transmit(audio_block_t *b, unsigned char index = 0) { b->ref_count++; out[index] = b; }
	audio_block_t *receiveReadOnly(unsigned int index = 0) {
		audio_block_t *b = inputQueue[index]; inputQueue[index] = nullptr; return b;
	}
	audio_block_t *receiveWritable(unsigned int index = 0) {
		audio_block_t *b = receiveReadOnly(index);
		if (b && b->ref_count > 1) {
			audio_block_t *c = allocate(); memcpy(c->data, b->data, sizeof(c->data)); release(b); b = c;
		}
		return b;
	}
};
