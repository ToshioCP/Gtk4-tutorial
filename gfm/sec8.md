Up: [README.md](../README.md),  Prev: [Section 7](sec7.md), Next: [Section 9](sec9.md)

# Defining a Final Class

## A Very Simple Editor

We made a very simple file viewer in the previous section.
Now we go on to rewrite it and turn it into a very simple editor.
Its source file is `tfe1.c` (text file editor 1) under [tfe](../src/tfe/) directory.

GtkTextView is a multi-line editor.
So, we don't need to write the editor from scratch.
We just add two things to the file viewer:

- Pointers to GFile instances.
- A text-save function.

There are a couple of ways to store the pointers.

- Use global variables
- Make a child class of GtkTextView and its each instance holds a pointer to the GFile instance.

Using global variables is easy to implement.
Define a sufficient size pointer array to GFile.
For example,

~~~C
GFile *f[20];
~~~

The variable `f[i]` corresponds to the file associated with the i-th GtkNotebookPage.

However, there are two problems.
First, the array has a fixed size.
If a user provides too many arguments (more than 20 in the example above), it becomes impossible to store all the GFile instances.
Second, global variables make maintenance difficult.
Our program is small so far, but as a program grows larger, maintaining global variables becomes increasingly challenging.
When you need to check a global variable, you must examine every part of the code that references it.

Making a child class is a good idea in terms of maintenance.
We prefer this approach over using global variables.

Note that we are discussing "child classes," not "child widgets."
These two concepts are entirely different: a "class" is a term within the GObject system, whereas a "widget" refers to the UI hierarchy.
If you are not familiar with GObject, please see:

- [GObject API reference](https://docs.gtk.org/gobject/)
- [GObject tutorial for beginners](https://toshiocp.github.io/Gobject-tutorial/)

A child class inherits everything from the parent and, in addition, extends its performance.
We will define TfeTextView as a child class of GtkTextView.
It has everything that GtkTextView has and adds a pointer to a GFile.

![Child object of GtkTextView](/src/images/child.png)

## How to Define a Child Class of GtkTextView

You need to know GObject system convention.
First, look at the program below.

```C
#define TFE_TYPE_TEXT_VIEW tfe_text_view_get_type ()
G_DECLARE_FINAL_TYPE (TfeTextView, tfe_text_view, TFE, TEXT_VIEW, GtkTextView)

struct _TfeTextView
{
  GtkTextView parent;
  GFile *file;
};

G_DEFINE_FINAL_TYPE (TfeTextView, tfe_text_view, GTK_TYPE_TEXT_VIEW);

static void
tfe_text_view_init (TfeTextView *tv) {
  /* Do something for instance initialization. */
}

static void
tfe_text_view_class_init (TfeTextViewClass *class) {
  /* Do something for class initialization. */
}

/* --- Some functions --- */
/* Functions here are public, used mainly for other objects. */

GtkWidget *
tfe_text_view_new (void) {
  return GTK_WIDGET (g_object_new (TFE_TYPE_TEXT_VIEW, NULL));
}
```

- The name "TfeTextView" is composed of two parts: "Tfe" and "TextView."
"Tfe" serves as the prefix (or namespace), while "TextView" represents the object name.
- There are three different identifier patterns.
TfeTextView (camel case), `tfe_text_view` (this is used for functions) and `TFE_TEXT_VIEW` (This is used to cast an object to TfeTextView).
- First, define the `TFE_TYPE_TEXT_VIEW` macro as `tfe_text_view_get_type()`.
Macro names follow the pattern `(prefix)_TYPE_(object)` and are written in uppercase.
The replacement text is always `(prefix)_(object)_get_type ()` and are written in lower case.
This definition must be put before `G_DECLARE_FINAL_TYPE` macro.
- The arguments of `G_DECLARE_FINAL_TYPE` macro are the child class name in camel case, lower case with underscore, prefix (upper case),
object (upper case with underscore) and parent class name (camel case).
The following two C structures are declared in the expansion of the macro.
  - `typedef struct _TfeTextView TfeTextView`
  - `typedef struct {GtkTextViewClass parent_class; } TfeTextViewClass;`
- These declarations tell us that TfeTextView and TfeTextViewClass are C structures.
"TfeTextView" has two meanings, class name and C structure name.
The C structure TfeTextView is called an instance.
Similarly, TfeTextViewClass is called a class.
- Declare the structure `_TfeTextView`.
The underscore is necessary.
The first member is the parent object (C structure).
Notice this is not a pointer but the object itself.
The second member and later are members of the child object.
TfeTextView structure has a pointer to a GFile instance as a member.
- `G_DEFINE_FINAL_TYPE` macro.
The arguments are the child object name in camel case, lower case with underscore and parent object type `(prefix)_TYPE_(module)`.
This macro is mainly used to register the new class to the type system.
The type system is a base system of GObject.
Every class has its own type.
The types of GObject, GtkWidget and TfeTextView are `G_TYPE_OBJECT`, `GTK_TYPE_WIDGET` and `TFE_TYPE_TEXT_VIEW` respectively.
For example, `TFE_TYPE_TEXT_VIEW` is a macro and it is expanded to a function `tfe_text_view_get_type()`.
It returns a unique GType identifier representing the type within the GObject.
- The instance init function `tfe_text_view_init ()` is called when the instance is created.
It is the same as a constructor in other object oriented languages.
- The class init function `tfe_text_view_class_init ()` is called when the class is created.
- Some public functions can be located between `tfe_text_view_class_init ()` and `tfe_text_view_new ()` functions.
Public functions are open to other instances and they can be called anywhere in the program.
They are the same as public method in other object oriented languages.
The variable `tv` contains a pointer to the TfeTextView object (C structure).
It has a member `file` and it is pointed to by `tv->file`.
- TfeTextView instance creation function is `tfe_text_view_new ()`.
Its name is `(prefix)_(object)_new`.
It uses `g_object_new ()` function to create the instance.
The arguments are `(prefix)_TYPE_(object)`, a list to initialize properties and `NULL`.
`NULL` is the end mark of the property list.
No property is initialized here.
And the return value is cast to GtkWidget.

This program shows the overview of how to define a child class.

## Close-request Signal

Imagine that you are using this editor.
First, you run the editor with arguments.
The arguments are filenames.
The editor reads the files and shows the window with the text of files in it.
Then you edit the text.
After you finish editing, you click on the close button of the window and quit the editor.
The editor updates files just before the window closes.

GtkWindow emits the "close-request" signal when the close button is clicked.
We will connect the signal and the handler `before_close ()`.
(A handler is a C function which is connected to a signal.)
The function `before_close ()` is called when the signal "close-request" is emitted.

```C
g_signal_connect (win, "close-request", G_CALLBACK (before_close), NULL);
```

The signal "close-request" is defined on the GtkWindow class and it is inherited by the descendant classes.
The first argument `win` is a GtkApplicationWindow, which is the child class of the GtkWindow class.
The macro `g_signal_connect ()` connects the "close-request" signal to the `before_close ()` handler.
The handler needs `G_CALLBACK` cast.
The `before_close ()` function is as follows.

```c
static gboolean
before_close (GtkWindow *win, GtkWidget *nb) {
  GtkWidget *scr;
  GtkWidget *tv;
  GFile *file;
  GtkTextBuffer *tb;
  GtkTextIter start_iter;
  GtkTextIter end_iter;
  char *contents;
  unsigned int n;
  unsigned int i;
  GError *err = NULL;

  n = gtk_notebook_get_n_pages (GTK_NOTEBOOK (nb));
  for (i = 0; i < n; ++i) {
    scr = gtk_notebook_get_nth_page (GTK_NOTEBOOK (nb), i);
    tv = gtk_scrolled_window_get_child (GTK_SCROLLED_WINDOW (scr));
    file = tfe_text_view_get_file (TFE_TEXT_VIEW (tv));
    tb = gtk_text_view_get_buffer (GTK_TEXT_VIEW (tv));
    gtk_text_buffer_get_bounds (tb, &start_iter, &end_iter);
    contents = gtk_text_buffer_get_text (tb, &start_iter, &end_iter, FALSE);
    if (file && ! g_file_replace_contents (file, contents, strlen (contents), NULL, TRUE, G_FILE_CREATE_NONE, NULL, NULL, &err)) {
      g_printerr ("%s.\n", err->message);
      g_clear_error (&err);
    }
    g_free (contents);
    tfe_text_view_set_file (TFE_TEXT_VIEW (tv), NULL);
  }
  return FALSE;
}
```

The numbers on the left are line numbers.

- 14: The number of note book pages is assigned to `n`.
- 15-28: For loop with regard to the index to each page.
- 16-18: `scr`, `tv` and `file` hold the pointers to the GtkScrolledWindow, TfeTextView and GFile.
The function `tfe_text_view_get_file ()` returns the pointer to the GFile instance that `tv` holds.
The GFile instance is owned by `tv`.
The function will be shown later.
- 19-21: `tb` holds a pointer to the GtkTextBuffer of the TfeTextView.
The function `gtk_text_buffer_get_bounds ()` assigns the start and end iterators of the buffer to `start_iter` and `end_iter` respectively.
An iterator represents a specific position within the buffer.
Then, `gtk_text_buffer_get_text ()` returns the text between `start_iter` and `end_iter`, which encompasses the entire content of the buffer.
- 22-25: The text is saved to the file.
If it fails, error messages are displayed.
The GError instance must be freed and the pointer `err` needs to be NULL for the next run in the loop.
- 26: `contents` are freed.
- 27: GFile is no longer needed. The function `tfe_tet_view_set_file ()` decrements the reference count of the GFile within `tv` and replaces it with a new GFile or `NULL`.
Reference counts will be explained in a later section ([section 11](sec11.md)).
When the reference count reaches zero, the GFile instance is automatically destroyed.

## Source code of tfe1.c

The following is the whole source code of `tfe1.c`.

```c
#include <gtk/gtk.h>

/* Define TfeTextView Widget which is the child class of GtkTextView */

#define TFE_TYPE_TEXT_VIEW tfe_text_view_get_type ()
G_DECLARE_FINAL_TYPE (TfeTextView, tfe_text_view, TFE, TEXT_VIEW, GtkTextView)

struct _TfeTextView
{
  GtkTextView parent;
  GFile *file;
};

G_DEFINE_FINAL_TYPE (TfeTextView, tfe_text_view, GTK_TYPE_TEXT_VIEW);

static void
tfe_text_view_init (TfeTextView *tv) {
  tv->file = NULL;
}

static void
tfe_text_view_class_init (TfeTextViewClass *class) {
}

void
tfe_text_view_set_file (TfeTextView *tv, GFile *f) {
  if (tv->file) {
    g_object_unref (tv->file);
  }
  if (f)
    g_object_ref (f); /* get the ownership of the GFile */
  tv->file = f;
}

GFile *
tfe_text_view_get_file (TfeTextView *tv) {
  return tv->file;
}

GtkWidget *
tfe_text_view_new (void) {
  return GTK_WIDGET (g_object_new (TFE_TYPE_TEXT_VIEW, NULL));
}

/* ---------- end of the definition of TfeTextView ---------- */

static gboolean
before_close (GtkWindow *win, GtkWidget *nb) {
  GtkWidget *scr;
  GtkWidget *tv;
  GFile *file;
  GtkTextBuffer *tb;
  GtkTextIter start_iter;
  GtkTextIter end_iter;
  char *contents;
  unsigned int n;
  unsigned int i;
  GError *err = NULL;

  n = gtk_notebook_get_n_pages (GTK_NOTEBOOK (nb));
  for (i = 0; i < n; ++i) {
    scr = gtk_notebook_get_nth_page (GTK_NOTEBOOK (nb), i);
    tv = gtk_scrolled_window_get_child (GTK_SCROLLED_WINDOW (scr));
    file = tfe_text_view_get_file (TFE_TEXT_VIEW (tv));
    tb = gtk_text_view_get_buffer (GTK_TEXT_VIEW (tv));
    gtk_text_buffer_get_bounds (tb, &start_iter, &end_iter);
    contents = gtk_text_buffer_get_text (tb, &start_iter, &end_iter, FALSE);
    if (file && ! g_file_replace_contents (file, contents, strlen (contents), NULL, TRUE, G_FILE_CREATE_NONE, NULL, NULL, &err)) {
      g_printerr ("%s.\n", err->message);
      g_clear_error (&err);
    }
    g_free (contents);
    tfe_text_view_set_file (TFE_TEXT_VIEW (tv), NULL);
  }
  return FALSE;
}

static void
app_activate (GApplication *app) {
  g_print ("You need to give filenames as arguments.\n");
}

static void
app_open (GApplication *app, GFile ** files, gint n_files, gchar *hint) {
  GtkWidget *win;
  GtkWidget *nb;
  GtkWidget *lab;
  GtkNotebookPage *nbp;
  GtkWidget *scr;
  GtkWidget *tv;
  GtkTextBuffer *tb;
  char *contents;
  gsize length;
  char *filename_bin, *filename_utf;
  int i;
  GError *err = NULL;

  win = gtk_application_window_new (GTK_APPLICATION (app));
  gtk_window_set_title (GTK_WINDOW (win), "file editor");
  gtk_window_set_default_size (GTK_WINDOW (win), 800, 600);

  nb = gtk_notebook_new ();
  gtk_window_set_child (GTK_WINDOW (win), nb);

  for (i = 0; i < n_files; i++) {
    if (g_file_load_contents (files[i], NULL, &contents, &length, NULL, &err)) {
      scr = gtk_scrolled_window_new ();
      tv = tfe_text_view_new ();
      tb = gtk_text_view_get_buffer (GTK_TEXT_VIEW (tv));
      gtk_text_view_set_wrap_mode (GTK_TEXT_VIEW (tv), GTK_WRAP_WORD_CHAR);
      gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (scr), tv);

      tfe_text_view_set_file (TFE_TEXT_VIEW (tv), files[i]);
      gtk_text_buffer_set_text (tb, contents, length);
      g_free (contents);
      filename_bin = g_file_get_basename (files[i]);
      filename_utf = g_filename_display_name (filename_bin);
      lab = gtk_label_new (filename_utf);
      g_free (filename_bin);
      g_free (filename_utf);
      gtk_notebook_append_page (GTK_NOTEBOOK (nb), scr, lab);
      nbp = gtk_notebook_get_page (GTK_NOTEBOOK (nb), scr);
      g_object_set (nbp, "tab-expand", TRUE, NULL);
    } else {
      g_printerr ("%s.\n", err->message);
      g_clear_error (&err);
    }
  }
  if (gtk_notebook_get_n_pages (GTK_NOTEBOOK (nb)) > 0) {
    g_signal_connect (win, "close-request", G_CALLBACK (before_close), nb);
    gtk_window_present (GTK_WINDOW (win));
  } else
    gtk_window_destroy (GTK_WINDOW (win));
}

int
main (int argc, char **argv) {
  GtkApplication *app;
  int stat;

  app = gtk_application_new ("com.github.ToshioCP.tfe1", G_APPLICATION_HANDLES_OPEN);
  g_signal_connect (app, "activate", G_CALLBACK (app_activate), NULL);
  g_signal_connect (app, "open", G_CALLBACK (app_open), NULL);
  stat = g_application_run (G_APPLICATION (app), argc, argv);
  g_object_unref (app);
  return stat;
}
```

- 25-33: The function `tfe_text_view_set_file ()` decreases the reference count of `tv->file` by one (`g_object_unref ()`) if `tv->file` is not `NULL`.
This means `tv` releases the GFile instance ownership.
Then, the function replaces `tv->file` with the new GFile `f` or `NULL`.
If it is a GFile, the function increases the reference count of `f` by one and `tv` gets the ownership of `f`.
For reference count, see [Section 11](sec11.md) for further information.
- 130: The "close-request" signal is connected to `before_close` handler.
The fourth argument is called "user data" and it will be the second argument of the signal handler.
So, `nb` is given to `before_close` as the second argument.

Now it's time to compile and run.

~~~
$ cd src/tfe
$ bash comp tfe1
$ ./a.out taketori.txt`.
~~~

Modify the content and close the window.
Make sure that the file is modified.

Now we got a very simple editor.
It's not smart.
We need more features like open, save, saveas, change font and so on.
We will add them in the following sections.

Up: [README.md](../README.md),  Prev: [Section 7](sec7.md), Next: [Section 9](sec9.md)
