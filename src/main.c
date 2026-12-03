//#include <stdio.h>
#include <gtk/gtk.h>
#include "radio21.h"


typedef struct {
    GtkWidget *display_label;
    float freq;
} AppData;


static void on_button_clicked(GtkButton *btn, gpointer user_data)
{
    AppData *data = user_data;
    data->freq += 0.1;

    char buffer[8];
    // Десятичный разделитель гарантированно в виде точки
    g_ascii_formatd(buffer, sizeof(buffer), "%05.1f", data->freq);
    gtk_label_set_text(GTK_LABEL(data->display_label), buffer);
}


static void apply_css(void)
{
    GtkCssProvider *provider = gtk_css_provider_new();
    const char *css =
        ".digital-display {"
        "  font-family: 'Monospace';"
        "  font-size: 48px;"
        "  font-weight: bold;"
        "  color: #00ff66;"
        "  background-color: #111814;"
        "  border: 2px solid #2e4036;"
        "  border-radius: 8px;"
        "  padding: 12px 24px;"
        "}";

    gtk_css_provider_load_from_string(provider, css);
    gtk_style_context_add_provider_for_display(
        gdk_display_get_default(),
        GTK_STYLE_PROVIDER(provider),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION
    );
    g_object_unref(provider);
}


static void on_activate(GtkApplication *app, gpointer user_data)
{
    apply_css();

    AppData *data = g_new0(AppData, 1);
    data->freq = 0;

    // 1. Загружаем интерфейс из .ui файла
    GtkBuilder *builder = gtk_builder_new_from_file("window.ui");

    // 2. Получаем виджеты по их id
    GtkWidget *window = GTK_WIDGET(gtk_builder_get_object(builder, "main_window"));
    data->display_label = GTK_WIDGET(gtk_builder_get_object(builder, "display_label"));
    GtkWidget *button = GTK_WIDGET(gtk_builder_get_object(builder, "inc_button"));

    // 3. Привязываем окно к приложению и подключаем сигналы
    gtk_window_set_application(GTK_WINDOW(window), app);
    g_signal_connect(button, "clicked", G_CALLBACK(on_button_clicked), data);
    g_signal_connect_swapped(window, "destroy", G_CALLBACK(g_free), data);

    gtk_window_present(GTK_WINDOW(window));

    // Освобождаем объект builder (виджеты при этом остаются жить)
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
