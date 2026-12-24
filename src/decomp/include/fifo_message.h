#ifndef FIFO_MESSAGE_H
#define FIFO_MESSAGE_H

typedef union {
    struct {
        unsigned int channel : 5;
        unsigned int error : 1;
        unsigned int value : 26;
    } fields;
    unsigned int word;
} FifoMessage;

#endif
