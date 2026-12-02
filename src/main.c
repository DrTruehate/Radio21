#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include "radio21.h"

#define SETTLE_US 200000  // Задержка для стабилизации частоты синтезатора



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
    sleep(1);
    set_mute(fd, 0);
    usleep(SETTLE_US);
    set_frequency(fd, 100.4);
    // Запрос параметров тюнера
    struct v4l2_tuner tuner;
    for(int i=0; i<100; ++i) {
        usleep(SETTLE_US);
        get_params(fd, &tuner);
        print_params(&tuner);
    }
    
    set_mute(fd, 1);
    close(fd);
    return EXIT_SUCCESS;
}
