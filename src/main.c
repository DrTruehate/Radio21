#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <strings.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/videodev2.h>


// Получение текущих настроек радио-тюнера
static int get_params(const int fd, struct v4l2_tuner *const params)
{
    bzero( params, sizeof(struct v4l2_tuner) );
    return ioctl(fd, VIDIOC_G_TUNER, params);
}

// Включение/выключение режима "Без звука"
static int set_mute(const int fd, const int mute)
{
    struct v4l2_control ctrl;
    ctrl.id = V4L2_CID_AUDIO_MUTE;
    ctrl.value = mute;
    return ioctl(fd, VIDIOC_S_CTRL, &ctrl);
}

// Установка частоты радиоприёма
static int set_frequency(const int fd, const float mhz, const unsigned int capability)
{
    struct v4l2_frequency freq;
    bzero( &freq, sizeof(freq) );
    freq.type = V4L2_TUNER_RADIO;
    freq.frequency = (capability & V4L2_TUNER_CAP_LOW) ?
                        (mhz * 16000) : (mhz * 16);
    return ioctl(fd, VIDIOC_S_FREQUENCY, &freq);
}

static void print_params(struct v4l2_tuner *const params)
{
    printf("params = {\n"
        "\t.index = %u,\n"
        "\t.name = %s,\n"
        "\t.type = %u,\n"
        "\t.capability = %u,\n"
        "\t.rangelow = %u,\n"
        "\t.rangehigh = %u,\n"
        "\t.rxsubchans = %u,\n"
        "\t.audmode = %u,\n"
        "\t.signal = %u,\n"
        "\t.afc = %u\n}\n",
        params->index, params->name, params->type, params->capability,
        params->rangelow, params->rangehigh, params->rxsubchans,
        params->audmode,params->signal,params->afc
    );
}


int main(void)
{
    const char *dev = "/dev/radio0";
    int fd = open(dev, O_RDWR);
    if(fd < 0) {
        perror("open()");
        return EXIT_FAILURE;
    }

    // 1. Запрос параметров тюнера (проверка шага частоты)
    struct v4l2_tuner tuner;
    if( get_params(fd, &tuner) ) {
        perror("get_params()");
        close(fd);
        return EXIT_FAILURE;
    }
    print_params(&tuner);

    // 2. Включение звука (снятие Mute)
    if( set_mute(fd, 0) ) perror("set_mute");

    // 3. Установка частоты
    float target_mhz = 100.5;
    if( set_frequency(fd, target_mhz, tuner.capability)
    ) perror("set_frequency()");

    // 4. Проверка уровня сигнала (поле signal: 0..65535)
    usleep(200000); // Пауза 200 мс для стабилизации синтезатора
    if(get_params(fd, &tuner) == 0) {
        printf("Частота: %.2f МГц | Сигнал: %d | Стерео: %s\n",
               target_mhz,
               tuner.signal,
               (tuner.rxsubchans & V4L2_TUNER_SUB_STEREO) ? "Да" : "Нет");
    }

    // Ожидание нажатия Enter перед выключением
    printf("Нажмите Enter для выключения звука и выхода...\n");
    getchar();

    // 5. Выключение звука (Mute) и закрытие устройства
    set_mute(fd, 1);
    close(fd);

    return EXIT_SUCCESS;
}
