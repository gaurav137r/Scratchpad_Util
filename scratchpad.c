#include <gtk/gtk.h>

// --- LOADING LOGIC ---
static void on_open_response(GObject *source_object, GAsyncResult *res, gpointer user_data) {
    GtkFileDialog *dialog = GTK_FILE_DIALOG(source_object);
    GtkTextBuffer *buffer = GTK_TEXT_BUFFER(user_data);
    GError *error = NULL;
    GFile *file = gtk_file_dialog_open_finish(dialog, res, &error);

    if (file) {
        char *contents;
        gsize length;
        if (g_file_load_contents(file, NULL, &contents, &length, NULL, &error)) {
            gtk_text_buffer_set_text(buffer, contents, length);
            g_free(contents);
        } else {
            g_print("Load failed: %s\n", error->message);
            g_clear_error(&error);
        }
        g_object_unref(file);
    }
}

static void open_file_dialog(GtkWidget *window, GtkWidget *textview) {
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(textview));
    GtkFileDialog *dialog = gtk_file_dialog_new();
    gtk_file_dialog_open(dialog, GTK_WINDOW(window), NULL, on_open_response, buffer);
}

// --- SAVING LOGIC ---
static void on_save_response(GObject *source_object, GAsyncResult *res, gpointer user_data) {
    GtkFileDialog *dialog = GTK_FILE_DIALOG(source_object);
    GtkTextBuffer *buffer = GTK_TEXT_BUFFER(user_data);
    GError *error = NULL;
    GFile *file = gtk_file_dialog_save_finish(dialog, res, &error);

    if (file) {
        GtkTextIter start, end;
        gtk_text_buffer_get_bounds(buffer, &start, &end);
        char *text = gtk_text_buffer_get_text(buffer, &start, &end, FALSE);
        
        if (!g_file_set_contents(g_file_get_path(file), text, -1, &error)) {
            g_print("Save failed: %s\n", error->message);
            g_clear_error(&error);
        }
        g_free(text);
        g_object_unref(file);
    }
}

static void save_file_dialog(GtkWidget *window, GtkWidget *textview) {
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(textview));
    GtkFileDialog *dialog = gtk_file_dialog_new();
    gtk_file_dialog_set_initial_name(dialog, "note.txt");
    gtk_file_dialog_save(dialog, GTK_WINDOW(window), NULL, on_save_response, buffer);
}

// --- KEYBOARD & GESTURES ---
static gboolean on_key_pressed(GtkEventControllerKey *c, guint keyval, guint keycode, GdkModifierType state, gpointer data) {
    GtkWidget *window = GTK_WIDGET(data);
    GtkWidget *scroll = gtk_window_get_child(GTK_WINDOW(window));
    GtkWidget *textview = gtk_scrolled_window_get_child(GTK_SCROLLED_WINDOW(scroll));

    if (keyval == GDK_KEY_Escape) {
        gtk_window_close(GTK_WINDOW(window));
        return TRUE;
    }

    if (state & GDK_CONTROL_MASK) {
        if (keyval == GDK_KEY_s || keyval == GDK_KEY_S) {
            save_file_dialog(window, textview);
            return TRUE;
        }
        if (keyval == GDK_KEY_o || keyval == GDK_KEY_O) {
            open_file_dialog(window, textview);
            return TRUE;
        }
    }
    return FALSE;
}

static void activate(GtkApplication *app, gpointer user_data) {
    GtkWidget *window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "Scratchpad");
    
    GtkIconTheme *icon_theme = gtk_icon_theme_get_for_display(gdk_display_get_default());
    gtk_icon_theme_add_resource_path(icon_theme, "/com/vi0let/scratchpad");
    gtk_window_set_icon_name(GTK_WINDOW(window), "app-icon.png");
    
    gtk_window_set_decorated(GTK_WINDOW(window), FALSE);
    gtk_window_set_resizable(GTK_WINDOW(window), TRUE);
    gtk_window_set_default_size(GTK_WINDOW(window), 800, 600);
//    gtk_window_fullscreen(GTK_WINDOW(window));

    GtkWidget *scroll = gtk_scrolled_window_new();
    gtk_widget_set_hexpand(scroll, TRUE);
    gtk_widget_set_vexpand(scroll, TRUE);
    gtk_scrolled_window_set_policy(
        GTK_SCROLLED_WINDOW(scroll),
        GTK_POLICY_NEVER,
        GTK_POLICY_AUTOMATIC
    );

    GtkWidget *textview = gtk_text_view_new();
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(textview), GTK_WRAP_WORD);
    gtk_text_view_set_left_margin(GTK_TEXT_VIEW(textview), 5);
    gtk_text_view_set_right_margin(GTK_TEXT_VIEW(textview), 5);
    gtk_text_view_set_top_margin(GTK_TEXT_VIEW(textview), 5);
    gtk_text_view_set_bottom_margin(GTK_TEXT_VIEW(textview), 5);
    gtk_widget_set_hexpand(textview, TRUE);
    gtk_widget_set_vexpand(textview, TRUE);

    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll), textview);
    gtk_window_set_child(GTK_WINDOW(window), scroll);


    GtkEventController *key = gtk_event_controller_key_new();
    g_signal_connect(key, "key-pressed", G_CALLBACK(on_key_pressed), window);
    gtk_widget_add_controller(window, key);

    GtkCssProvider *css = gtk_css_provider_new();
    gtk_css_provider_load_from_string(css,
        "window { background-color: #1e1e1e; }"
        "textview { font-size: 18px; font-family: monospace; "
        "background-color: #1e1e1e; color: #d4d4d4; }"
        "padding: 0; border: none; }");
    gtk_style_context_add_provider_for_display(
        gdk_display_get_default(),
        GTK_STYLE_PROVIDER(css),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

    gtk_window_present(GTK_WINDOW(window));
    g_set_prgname("com.vi0let.scratchpad");
}

int main(int argc, char *argv[]) {
    GtkApplication *app = gtk_application_new(
        "com.vi0let.scratchpad",
        G_APPLICATION_DEFAULT_FLAGS
    );
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}
