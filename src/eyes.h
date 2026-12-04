#ifndef EYES_H
#define EYES_H

class Eyes
{
public:
    static void draw_open(float pupil_y, float pupil_x, float eyebrows_low, float pupil_size, float eyebrow_angle, unsigned char *buffer);
    static void draw_half_open(unsigned char *buffer);
    static void draw_closed(unsigned char *buffer);
    static void draw_wink(float pupil_y, float pupil_x, float eyebrows_low, float pupil_size, float eyebrow_angle, unsigned char *buffer);
    static void draw_suspicious(float pupil_x, unsigned char *buffer);
    static void draw_cross_eyed(float pupil_y, float pupil_size, unsigned char *buffer);
    static void draw_laughing(int bounce_y, unsigned char *buffer);
    static void draw_dizzy(float angle_offset, unsigned char *buffer);
};

#endif // EYES_H