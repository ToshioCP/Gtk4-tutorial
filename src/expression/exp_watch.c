#include <gtk/gtk.h>

struct watch_data {
  GtkExpression *expression;
  GtkExpressionWatch *watch;
};

static void
notify (gpointer user_data) {
  struct watch_data *data = (struct watch_data *) user_data;
  GValue value = G_VALUE_INIT;

  if (gtk_expression_watch_evaluate (data->watch, &value)) {
    g_print ("width = %d\n", g_value_get_int (&value));
    g_value_unset (&value);
  }
}

static void
data_free (gpointer user_data) {
  struct watch_data *data = (struct watch_data *) user_data;
  gtk_expression_unref (data->expression);
  g_free (data);
}

static void
app_activate (GApplication *application) {
  GtkApplication *app = GTK_APPLICATION (application);
  GtkWindow *win = gtk_application_get_active_window (app);

  if (win == NULL) {
    win = GTK_WINDOW (gtk_application_window_new (app));
    struct watch_data *data = g_new0 (struct watch_data, 1);
    data->expression = gtk_property_expression_new (GTK_TYPE_WINDOW, NULL, "default-width");
    data->watch = gtk_expression_watch (data->expression, win, notify, data, data_free);
  }
  gtk_window_present (win);
}

#define APPLICATION_ID "com.github.ToshioCP.exp_watch"

int
main (int argc, char **argv) {
  GtkApplication *app;
  int stat;

  app = gtk_application_new (APPLICATION_ID, G_APPLICATION_DEFAULT_FLAGS);
  g_signal_connect (app, "activate", G_CALLBACK (app_activate), NULL);
  stat = g_application_run (G_APPLICATION (app), argc, argv);
  g_object_unref (app);
  return stat;
}
