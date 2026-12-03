#include <glib.h>
#include <gtk/gtk.h>
#include "radio21.h"

static void on_activate(GtkApplication *app, gpointer user_data)
{
    // Создаем объект GtkBuilder и загружаем определение интерфейса из файла builder.ui
    GtkBuilder *builder = gtk_builder_new_from_file("builder.ui");
     
    // получаем объект GtkWindow по идентификатору "window"
    GObject* window = gtk_builder_get_object(builder, "window");
    // устанавливаем окно приложения
    gtk_window_set_application(GTK_WINDOW (window), app);
    // GtkBuilder больше не нужен, удаляем его
    g_object_unref(builder);
    // отображаем окно
    gtk_window_present (GTK_WINDOW (window));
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
