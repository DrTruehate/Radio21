#include <fcntl.h>
#include <glib.h>
#include <gtk/gtk.h>
#include "radio21.h"

#define DEV_PATH    "/dev/radio0"
#define SETTLE_US   200000  // Задержка для стабилизации частоты синтезатора


typedef struct {
    GtkWidget *display_label;
    GtkWidget *scale;
    int fd;// Дескриптор устройства
    float freq;// Текущая частота радиоприёма
} AppData;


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


static void on_checkbox_toggled(GtkCheckButton *btn, gpointer user_data)
{
    AppData *data = user_data;

    if( gtk_check_button_get_active(btn) ) set_mute(data->fd, 1);
    else set_mute(data->fd, 0);
}


static void on_destroy(gpointer user_data)
{
    AppData *data = user_data;

    set_mute(data->fd, 1);// Режим "Без звука"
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

    gtk_window_present(GTK_WINDOW(window));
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
