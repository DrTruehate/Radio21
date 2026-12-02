#include <fcntl.h>
#include <strings.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include "radio21.h"

// Получение текущих настроек радио-тюнера
int get_params(const int fd, struct v4l2_tuner *const params)
{
    bzero( params, sizeof(struct v4l2_tuner) );
    return ioctl(fd, VIDIOC_G_TUNER, params);
}

// Проверка установки режима "Без звука"
int get_mute(const int fd, int *const mute)
{
    struct v4l2_control ctrl = { .id = V4L2_CID_AUDIO_MUTE };
    int ret = ioctl(fd, VIDIOC_G_CTRL, &ctrl);
    *mute = ctrl.value;
    return ret;
}

// Включение/выключение режима "Без звука"
int set_mute(const int fd, const int mute)
{
    struct v4l2_control ctrl = { .id = V4L2_CID_AUDIO_MUTE, .value = mute };
    return ioctl(fd, VIDIOC_S_CTRL, &ctrl);
}

// Чтение установленной частоты радиоприёма
int get_frequency(const int fd, float *const mhz)
{
    struct v4l2_frequency freq = {0};
    int ret = ioctl(fd, VIDIOC_G_FREQUENCY, &freq);
    *mhz = freq.frequency / 16000.0;
    return ret;
}

// Установка частоты радиоприёма
int set_frequency(const int fd, const float mhz)
{
    struct v4l2_frequency freq = {0};
    freq.type = V4L2_TUNER_RADIO;
    freq.frequency = mhz * 16000;
    return ioctl(fd, VIDIOC_S_FREQUENCY, &freq);
}
