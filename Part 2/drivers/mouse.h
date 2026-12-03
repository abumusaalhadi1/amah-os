#ifndef MOUSE_H
#define MOUSE_H

struct mouse_state {
    int x;
    int y;
    unsigned int buttons;
    unsigned int pressed;
    unsigned int packets;
};

int mouse_init(void);
void mouse_receive(unsigned char data);
void mouse_reset_position(void);
void mouse_get_state(struct mouse_state *state);

#endif
