#include <gtk/gtk.h>
#include "radio21.h"


typedef struct {
    GtkWidget *display_label;
    float freq;
} AppData;


// Обработчик перемещения ползунка слайдера
static void on_scale_value_changed(GtkRange *range, gpointer user_data)
{
    AppData *data = user_data;
    
    // Получаем текущее значение слайдера
    data->freq = gtk_range_get_value(range);

    char buffer[8];
    g_ascii_formatd(buffer, sizeof(buffer), "%05.1f", data->freq);
    gtk_label_set_text(GTK_LABEL(data->display_label), buffer);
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


static void on_activate(GtkApplication *app, gpointer user_data)
{
    apply_css("digital.css");

    AppData *data = g_new0(AppData, 1);
    data->freq = 90.0;

    GtkBuilder *builder = gtk_builder_new_from_file("window.ui");

    GtkWidget *window = GTK_WIDGET(gtk_builder_get_object(builder, "main_window"));
    data->display_label = GTK_WIDGET(gtk_builder_get_object(builder, "display_label"));
    GtkWidget *scale = GTK_WIDGET(gtk_builder_get_object(builder, "value_scale"));

    gtk_window_set_application(GTK_WINDOW(window), app);
    
    // Подключаем сигнал изменения значения слайдера
    g_signal_connect(scale, "value-changed", G_CALLBACK(on_scale_value_changed), data);
    g_signal_connect_swapped(window, "destroy", G_CALLBACK(g_free), data);

    // Установка начального положения ползунка из переменной
    gtk_range_set_value(GTK_RANGE(scale), data->freq);

    gtk_window_present(GTK_WINDOW(window));
    g_object_unref(builder);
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
