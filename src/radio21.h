#include <linux/videodev2.h>

// Получение текущих настроек радио-тюнера
int get_params(const int fd, struct v4l2_tuner *const params);
// Проверка установки режима "Без звука"
int get_mute(const int fd, int *const mute);
// Включение/выключение режима "Без звука"
int set_mute(const int fd, const int mute);
// Чтение установленной частоты радиоприёма
int get_frequency(const int fd, float *const mhz);
// Установка частоты радиоприёма
int set_frequency(const int fd, const float mhz);
