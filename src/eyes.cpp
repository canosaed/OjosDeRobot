#include "eyes.h"
#include <cmath>
#include <cstring>

const int SCREEN_WIDTH = 128;
const int SCREEN_HEIGHT = 64;
const int BUFFER_SIZE = SCREEN_WIDTH * SCREEN_HEIGHT / 8;

// --- PROPORCIONES ESTILO ANIME / CHIBI ---
const int EYE_CENTER_Y = 34;         // Ligeramente mas abajo (mas tierno)
const int LEFT_EYE_CENTER_X = 36;    // Ojos un poco mas juntos al centro
const int EYE_SEPARATION = 56;       // Separacion proporcional al nuevo tamano
const int EYE_R = 21;                // Ojo blanco mas chico y compacto (antes 28)
const int IRIS_R = 12;               // Iris grande y expresivo (antes 9)
const float PUPIL_R_MIN = 2.5f;      // Pupila minima en susto/enojo
const float PUPIL_R_MAX = 8.5f;      // Pupila grande y dulce (antes 7.0)
const float IRIS_SHIFT_X = 6.5f;     // Desplazamiento adaptado al ojo chico
const float IRIS_SHIFT_Y = 6.5f;

// Cejas mas suaves y cercanas al ojo
const int EYEBROW_Y_BASE = 16;
const int EYEBROW_Y_RANGE = 10;
const float EYEBROW_ANGLE_LIMIT = 10.0f;

// Ojos cerrados y entrecerrados proporcionados
const int CLOSED_EYE_Y = 34;
const int CLOSED_EYE_LENGTH = 30;
const int CLOSED_EYE_THICKNESS = 3;

const int UPPER_EYELID_Y = 28;
const int LOWER_EYELID_Y = 40;

namespace
{
    unsigned char sclera_mask[BUFFER_SIZE];
    bool sclera_mask_generated = false;

    void generate_sclera_mask()
    {
        if (sclera_mask_generated)
            return;

        memset(sclera_mask, 0, BUFFER_SIZE);
        for (int i = 0; i < 2; i++)
        {
            int eye_center_x = LEFT_EYE_CENTER_X + i * EYE_SEPARATION;
            for (int y = 0; y < SCREEN_HEIGHT; y++)
            {
                for (int x = eye_center_x - EYE_R; x < eye_center_x + EYE_R; x++)
                {
                    float dx_eye = (float)(x - eye_center_x) / EYE_R;
                    float dy_eye = (float)(y - EYE_CENTER_Y) / EYE_R;
                    if (dx_eye * dx_eye + dy_eye * dy_eye <= 1.0f)
                    {
                        int pixel = y * SCREEN_WIDTH + x;
                        sclera_mask[pixel / 8] |= (1 << (7 - (pixel % 8)));
                    }
                }
            }
        }
        sclera_mask_generated = true;
    }

    void set_pixel(int x, int y, unsigned char *buffer)
    {
        if (x < 0 || x >= SCREEN_WIDTH || y < 0 || y >= SCREEN_HEIGHT) return;
        int pixel = y * SCREEN_WIDTH + x;
        buffer[pixel / 8] |= (1 << (7 - (pixel % 8)));
    }

    void clear_pixel(int x, int y, unsigned char *buffer)
    {
        if (x < 0 || x >= SCREEN_WIDTH || y < 0 || y >= SCREEN_HEIGHT) return;
        int pixel = y * SCREEN_WIDTH + x;
        buffer[pixel / 8] &= ~(1 << (7 - (pixel % 8)));
    }

    void clear_buffer(unsigned char *buffer)
    {
        memset(buffer, 0, BUFFER_SIZE);
    }

    void draw_single_open_eye(int i, float pupil_y, float pupil_x, float eyebrows_low, float pupil_size, float eyebrow_angle, unsigned char *buffer)
    {
        float pupil_r = PUPIL_R_MIN + (PUPIL_R_MAX - PUPIL_R_MIN) * pupil_size;
        int eye_center_x = LEFT_EYE_CENTER_X + i * EYE_SEPARATION;

        float iris_cx = eye_center_x + pupil_x * IRIS_SHIFT_X;
        float iris_cy = EYE_CENTER_Y + pupil_y * IRIS_SHIFT_Y;

        int eyebrow_y_base_pos = EYEBROW_Y_BASE + (int)(eyebrows_low * EYEBROW_Y_RANGE);
        float current_eyebrow_angle = (i == 1) ? -eyebrow_angle : eyebrow_angle;
        current_eyebrow_angle = fmaxf(-EYEBROW_ANGLE_LIMIT, fminf(EYEBROW_ANGLE_LIMIT, current_eyebrow_angle));
        float tan_angle = tanf(current_eyebrow_angle * M_PI / 180.0f);

        // 1. Dibujar iris oscuro grande
        for (int y = roundf(iris_cy) - IRIS_R; y <= roundf(iris_cy) + IRIS_R; y++)
        {
            for (int x = roundf(iris_cx) - IRIS_R; x <= roundf(iris_cx) + IRIS_R; x++)
            {
                float dx_iris = x - iris_cx;
                float dy_iris = y - iris_cy;
                if (dx_iris * dx_iris + dy_iris * dy_iris <= IRIS_R * IRIS_R)
                {
                    clear_pixel(x, y, buffer);
                }
            }
        }

        // 2. Dibujar pupila blanca interior
        for (int y = roundf(iris_cy) - pupil_r; y <= roundf(iris_cy) + pupil_r; y++)
        {
            for (int x = roundf(iris_cx) - pupil_r; x <= roundf(iris_cx) + pupil_r; x++)
            {
                float dx_pupil = x - iris_cx;
                float dy_pupil = y - iris_cy;
                if (dx_pupil * dx_pupil + dy_pupil * dy_pupil <= pupil_r * pupil_r)
                {
                    set_pixel(x, y, buffer);
                }
            }
        }

        // 3. Destello de brillo estilo anime en la esquina superior izquierda del iris
        int shine_x = roundf(iris_cx) - 5;
        int shine_y = roundf(iris_cy) - 5;
        set_pixel(shine_x, shine_y, buffer);
        set_pixel(shine_x + 1, shine_y, buffer);
        set_pixel(shine_x, shine_y + 1, buffer);
        set_pixel(shine_x + 1, shine_y + 1, buffer);

        // 4. Recortar parpado/ceja superior
        for (int x_offset = -EYE_R; x_offset <= EYE_R; x_offset++)
        {
            int x = eye_center_x + x_offset;
            int eyebrow_y_at_x = eyebrow_y_base_pos + roundf(tan_angle * x_offset);
            for (int y = 0; y < eyebrow_y_at_x; y++)
            {
                clear_pixel(x, y, buffer);
            }
        }
    }
}

void Eyes::draw_open(float pupil_y, float pupil_x, float eyebrows_low, float pupil_size, float eyebrow_angle, unsigned char *buffer)
{
    generate_sclera_mask();
    memcpy(buffer, sclera_mask, BUFFER_SIZE);

    for (int i = 0; i < 2; i++)
    {
        draw_single_open_eye(i, pupil_y, pupil_x, eyebrows_low, pupil_size, eyebrow_angle, buffer);
    }
}

void Eyes::draw_wink(float pupil_y, float pupil_x, float eyebrows_low, float pupil_size, float eyebrow_angle, unsigned char *buffer)
{
    generate_sclera_mask();
    memcpy(buffer, sclera_mask, BUFFER_SIZE);

    draw_single_open_eye(0, pupil_y, pupil_x, eyebrows_low, pupil_size, eyebrow_angle, buffer);

    int right_center_x = LEFT_EYE_CENTER_X + EYE_SEPARATION;
    for (int y = 0; y < SCREEN_HEIGHT; y++)
    {
        for (int x = right_center_x - EYE_R - 2; x <= right_center_x + EYE_R + 2; x++)
        {
            clear_pixel(x, y, buffer);
        }
    }

    // Guino en arco tierno (^) en el ojo derecho
    int arch_r = 13;
    int thickness = 3;
    int cy = EYE_CENTER_Y + 5;
    for (int y = cy - arch_r - thickness; y <= cy; y++)
    {
        for (int x = right_center_x - arch_r - thickness; x <= right_center_x + arch_r + thickness; x++)
        {
            float dist = sqrtf((x - right_center_x) * (x - right_center_x) + (y - cy) * (y - cy));
            if (dist <= arch_r && dist >= (arch_r - thickness))
            {
                set_pixel(x, y, buffer);
            }
        }
    }
}

void Eyes::draw_suspicious(float pupil_x, unsigned char *buffer)
{
    generate_sclera_mask();
    memcpy(buffer, sclera_mask, BUFFER_SIZE);

    draw_single_open_eye(0, 0.0f, pupil_x, 0.25f, 0.45f, -3.0f, buffer);
    draw_single_open_eye(1, 0.0f, pupil_x, 0.85f, 0.45f, 0.0f, buffer);

    int right_center_x = LEFT_EYE_CENTER_X + EYE_SEPARATION;
    for (int y = 0; y < 31; y++)
    {
        for (int x = right_center_x - EYE_R; x <= right_center_x + EYE_R; x++)
        {
            clear_pixel(x, y, buffer);
        }
    }
}

void Eyes::draw_cross_eyed(float pupil_y, float pupil_size, unsigned char *buffer)
{
    generate_sclera_mask();
    memcpy(buffer, sclera_mask, BUFFER_SIZE);

    draw_single_open_eye(0, pupil_y, 1.0f, 0.1f, pupil_size, 5.0f, buffer);
    draw_single_open_eye(1, pupil_y, -1.0f, 0.1f, pupil_size, 5.0f, buffer);
}

void Eyes::draw_laughing(int bounce_y, unsigned char *buffer)
{
    clear_buffer(buffer);
    int arch_r = 14; // Arco mas compacto acorde al nuevo tamano
    int thickness = 3;

    for (int i = 0; i < 2; i++)
    {
        int cx = LEFT_EYE_CENTER_X + i * EYE_SEPARATION;
        int cy = EYE_CENTER_Y + 6 + bounce_y;

        for (int y = cy - arch_r - thickness; y <= cy; y++)
        {
            for (int x = cx - arch_r - thickness; x <= cx + arch_r + thickness; x++)
            {
                float dist = sqrtf((x - cx) * (x - cx) + (y - cy) * (y - cy));
                if (dist <= arch_r && dist >= (arch_r - thickness))
                {
                    set_pixel(x, y, buffer);
                }
            }
        }
    }
}

void Eyes::draw_dizzy(float angle_offset, unsigned char *buffer)
{
    clear_buffer(buffer);

    for (int i = 0; i < 2; i++)
    {
        int cx = LEFT_EYE_CENTER_X + i * EYE_SEPARATION;
        int cy = EYE_CENTER_Y;
        float dir = (i == 0) ? 1.0f : -1.0f;

        for (float t = 0.0f; t < 3.4f * M_PI; t += 0.08f)
        {
            float r = 2.0f + (t / (3.4f * M_PI)) * (EYE_R - 3.0f);
            float theta = dir * t + angle_offset;
            int px = cx + roundf(r * cosf(theta));
            int py = cy + roundf(r * sinf(theta));

            set_pixel(px, py, buffer);
            set_pixel(px + 1, py, buffer);
            set_pixel(px, py + 1, buffer);
        }
    }
}

void Eyes::draw_half_open(unsigned char *buffer)
{
    const float pupil_y = 0.0f;
    const float pupil_x = 0.0f;
    const float pupil_size = 0.4f;

    clear_buffer(buffer);
    float pupil_r = PUPIL_R_MIN + (PUPIL_R_MAX - PUPIL_R_MIN) * pupil_size;

    for (int i = 0; i < 2; i++)
    {
        int eye_center_x = LEFT_EYE_CENTER_X + i * EYE_SEPARATION;
        float iris_cx = eye_center_x + pupil_x * IRIS_SHIFT_X;
        float iris_cy = EYE_CENTER_Y + pupil_y * IRIS_SHIFT_Y;

        for (int y = 0; y < SCREEN_HEIGHT; y++)
        {
            for (int x = eye_center_x - EYE_R; x < eye_center_x + EYE_R; x++)
            {
                float dx_eye = (float)(x - eye_center_x) / EYE_R;
                float dy_eye = (float)(y - EYE_CENTER_Y) / EYE_R;

                if (dx_eye * dx_eye + dy_eye * dy_eye <= 1.0f)
                {
                    if (y < UPPER_EYELID_Y || y > LOWER_EYELID_Y)
                        continue;

                    float dx_iris = x - iris_cx;
                    float dy_iris = y - iris_cy;

                    if (dx_iris * dx_iris + dy_iris * dy_iris > IRIS_R * IRIS_R ||
                        (x - iris_cx) * (x - iris_cx) + (y - iris_cy) * (y - iris_cy) <= pupil_r * pupil_r)
                    {
                        set_pixel(x, y, buffer);
                    }
                }
            }
        }
    }
}

void Eyes::draw_closed(unsigned char *buffer)
{
    clear_buffer(buffer);

    for (int i = 0; i < 2; i++)
    {
        int eye_center_x = LEFT_EYE_CENTER_X + i * EYE_SEPARATION;
        int eye_start_x = eye_center_x - CLOSED_EYE_LENGTH / 2;
        int eye_end_x = eye_center_x + CLOSED_EYE_LENGTH / 2;

        for (int y = CLOSED_EYE_Y; y < CLOSED_EYE_Y + CLOSED_EYE_THICKNESS; y++)
        {
            for (int x = eye_start_x; x < eye_end_x; x++)
            {
                set_pixel(x, y, buffer);
            }
        }
    }
}
