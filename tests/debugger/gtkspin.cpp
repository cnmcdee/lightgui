// Debugger test target: GTK app that sits in gtk_main forever (no timers).
// Used to probe Stop/interrupt behaviour on a GUI app.
#include <gtk/gtk.h>

int main(int argc, char** argv) {
    gtk_init(&argc, &argv);
    GtkWidget* win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(win), "Debugger GTK Spin");
    gtk_window_set_default_size(GTK_WINDOW(win), 300, 120);
    g_signal_connect(win, "destroy", G_CALLBACK(gtk_main_quit), nullptr);
    gtk_widget_show_all(win);
    gtk_main();
    return 0;
}
