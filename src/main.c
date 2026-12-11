#include <fcntl.h>
#include <glib.h>
#include <gtk/gtk.h>
#include "radio21.h"

#define DEV_PATH    "/dev/radio0"


typedef struct {
    GtkWidget *display_label;
    GtkWidget *scale;
    int fd;// Дескриптор устройства
    float freq;// Текущая частота радиоприёма
} AppData;

static int signal_flag = FALSE;
static int is_signal_thread_running = TRUE;


/* Добавление описания стилей к проекту из файла */
static void apply_css(const char *path)
{
    GtkCssProvider *provider = gtk_css_provider_new();

    gtk_css_provider_load_from_path(provider, path);
    gtk_style_context_add_provider_for_display(
        gdk_display_get_default(),
        GTK_STYLE_PROVIDER(provider),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION
    );
    g_object_unref(provider);
}


// Обработчик перемещения ползунка слайдера
static void on_scale_value_changed(GtkRange *range, gpointer user_data)
{
    AppData *data = user_data;
    
    // Получаем текущее значение слайдера
    data->freq = gtk_range_get_value(range);
    set_frequency(data->fd, data->freq);

    char buffer[8];
    g_ascii_formatd(buffer, sizeof(buffer), "%05.1f", data->freq);
    gtk_label_set_text(GTK_LABEL(data->display_label), buffer);
}


static void on_checkbox_toggled(GtkCheckButton *btn, gpointer user_data)
{
    AppData *data = user_data;

    if( gtk_check_button_get_active(btn) ) set_mute(data->fd, 1);
    else set_mute(data->fd, 0);
}


/* Обработка детектора радиосигнала */
static gpointer signal_thread(gpointer user_data)
{
    AppData *data = user_data;
    struct v4l2_tuner params;

    while( g_atomic_int_get(&is_signal_thread_running) ) {
        get_params(data->fd, &params);
        if(params.signal) {
            g_atomic_int_set(&signal_flag, TRUE);
            g_usleep(500 * 1000);
        } else {
            g_atomic_int_set(&signal_flag, FALSE);
            g_usleep(200 * 1000);
        }
    }

    return NULL;
}


// Таймер главного потока: читает признак наличия радиосигнала
static gboolean poll_signal_flag_cb(gpointer user_data)
{
    GtkWidget *label = GTK_WIDGET(user_data);
    int flag = g_atomic_int_get(&signal_flag);

    if(flag == FALSE) {
        gtk_label_set_markup(GTK_LABEL(label),
            "<span foreground='#808080'>Signal</span>");
    } else {
        gtk_label_set_markup(GTK_LABEL(label),
            "<span foreground='#00ff00'>Signal</span>");
    }

    return G_SOURCE_CONTINUE; // Продолжать периодический вызов
}


// Уменьшить на 0.1
static void on_dec_clicked(GtkButton *btn, gpointer user_data)
{
    AppData *data = user_data;
    double current = gtk_range_get_value(GTK_RANGE(data->scale));
    // Округляем до десятых, чтобы избежать накопления погрешности float
    double next = round((current - 0.1) * 10.0) / 10.0;
    gtk_range_set_value(GTK_RANGE(data->scale), next);
}


// Увеличить на 0.1
static void on_inc_clicked(GtkButton *btn, gpointer user_data)
{
    AppData *data = user_data;
    double current = gtk_range_get_value(GTK_RANGE(data->scale));
    double next = round((current + 0.1) * 10.0) / 10.0;
    gtk_range_set_value(GTK_RANGE(data->scale), next);
}


static void on_destroy(gpointer user_data)
{
    AppData *data = user_data;

    set_mute(data->fd, 1);// Режим "Без звука"
    g_atomic_int_set(&is_signal_thread_running, FALSE);
    close(data->fd);
    g_free(data);
}


static void on_activate(GtkApplication *app, gpointer user_data)
{
    AppData *data = g_new0(AppData, 1);
    data->fd = open(DEV_PATH, O_RDWR);
    if(data->fd < 0) {
        g_printerr( "open(%s): %s\n", DEV_PATH, g_strerror(errno) );
        g_free(data);
        return;
    }

    set_mute(data->fd, 0);// Выключение режима "Без звука"
    get_frequency(data->fd, &data->freq);

    apply_css("styles.css");
    GtkBuilder *builder = gtk_builder_new();
    GError *error = NULL;
    if( !gtk_builder_add_from_file(builder, "window.ui", &error) ) {
        g_printerr("Ошибка загрузки UI: %s\n", error->message);
        g_clear_error(&error);
        g_object_unref(builder);
        on_destroy(data);
        return;
    }

    GtkWidget *window = GTK_WIDGET( gtk_builder_get_object(builder, "main_window") );
    data->display_label = GTK_WIDGET( gtk_builder_get_object(builder, "display_label") );
    data->scale = GTK_WIDGET( gtk_builder_get_object(builder, "value_scale") );
    GtkWidget *signal_label = GTK_WIDGET( gtk_builder_get_object(builder, "signal_label") );
    GtkWidget *mute_btn = GTK_WIDGET( gtk_builder_get_object(builder, "check_mute") );
    GtkWidget *dec_btn = GTK_WIDGET( gtk_builder_get_object(builder, "dec_button") );
    GtkWidget *inc_btn = GTK_WIDGET( gtk_builder_get_object(builder, "inc_button") );

    gtk_window_set_application(GTK_WINDOW(window), app);
    
    // Подключаем сигналы
    g_signal_connect(data->scale, "value-changed", G_CALLBACK(on_scale_value_changed), data);
    g_signal_connect(mute_btn, "toggled", G_CALLBACK(on_checkbox_toggled), data);
    g_signal_connect(dec_btn, "clicked", G_CALLBACK(on_dec_clicked), data);
    g_signal_connect(inc_btn, "clicked", G_CALLBACK(on_inc_clicked), data);
    g_signal_connect_swapped(window, "destroy", G_CALLBACK(on_destroy), data);

    // Установка начального положения ползунка из переменной
    gtk_range_set_value(GTK_RANGE(data->scale), data->freq);
    on_scale_value_changed(GTK_RANGE(data->scale), data);

    GThread *thread = g_thread_new("signal_thread", signal_thread, data);
    g_thread_unref(thread);

    // Период обновления метки сигнала: 200 миллисекунд
    g_timeout_add(200, poll_signal_flag_cb, signal_label);

    gtk_window_present( GTK_WINDOW(window) );
    g_object_unref(builder);// Объект больше не нужен
}


int main(int argc, char **argv)
{
    // Создание объекта графического приложения
    GtkApplication *app = gtk_application_new(  "com.example.GtkApp", 
                                                G_APPLICATION_DEFAULT_FLAGS );
    g_signal_connect(app, "activate", G_CALLBACK(on_activate), NULL);
    // Запуск приложения
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    // Высвобождение памяти после завершения приложения
    g_object_unref(app);

    return status;
}
