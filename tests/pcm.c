#include "../pcm.h"
#include <assert.h>
int main(void) {
    assert(pcm(0)==0 && pcm(255)==0);
    assert(pcm(0x4000)==1 && pcm(0xffffc000)==-1);
    assert(pcm(0x7fffff00)==32767 && pcm(0x80000000)==-32768);
}
