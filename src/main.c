#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <strings.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/videodev2.h>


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
    bzero( &tuner, sizeof(tuner) );
    tuner.index = 0;
    if(ioctl(fd, VIDIOC_G_TUNER, &tuner) < 0) {
        perror("VIDIOC_G_TUNER");
        close(fd);
        return EXIT_FAILURE;
    }

    // 2. Включение звука (снятие Mute)
    struct v4l2_control ctrl;
    bzero( &ctrl, sizeof(ctrl) );
    ctrl.id = V4L2_CID_AUDIO_MUTE;
    ctrl.value = 0;
    if(ioctl(fd, VIDIOC_S_CTRL, &ctrl) < 0) {
        perror("VIDIOC_S_CTRL (unmute)");
    }

    // 3. Установка частоты 101.2 МГц
    struct v4l2_frequency freq;
    bzero( &freq, sizeof(freq) );
    freq.tuner = 0;
    freq.type = V4L2_TUNER_RADIO;
    double target_mhz = 101.4;
    freq.frequency = (tuner.capability & V4L2_TUNER_CAP_LOW)
                     ? (unsigned int)(target_mhz * 16000.0)
                     : (unsigned int)(target_mhz * 16.0);

    if(ioctl(fd, VIDIOC_S_FREQUENCY, &freq) < 0) {
        perror("VIDIOC_S_FREQUENCY");
    }

    // 4. Проверка уровня сигнала (поле signal: 0..65535)
    usleep(200000); // Пауза 200 мс для стабилизации синтезатора
    if(ioctl(fd, VIDIOC_G_TUNER, &tuner) == 0) {
        printf("Частота: %.2f МГц | Сигнал: %d | Стерео: %s\n",
               target_mhz,
               tuner.signal,
               (tuner.rxsubchans & V4L2_TUNER_SUB_STEREO) ? "Да" : "Нет");
    }

    // Ожидание нажатия Enter перед выключением
    printf("Нажмите Enter для выключения звука и выхода...\n");
    getchar();

    // 5. Выключение звука (Mute) и закрытие устройства
    ctrl.value = 1;
    ioctl(fd, VIDIOC_S_CTRL, &ctrl);
    close(fd);

    return EXIT_SUCCESS;
}
