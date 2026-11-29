Up: [README.md](../README.md),  Prev: [Section 33](sec33.md), Next: [Section 35](sec35.md)

# GtkExpression

GtkExpression is a fundamental type.
It is not a descendant of GObject.
GtkExpression provides a way to describe references to values.
A GtkExpression needs to be evaluated to obtain its value.

This is similar to an arithmetic calculation:

```
1 + 2 = 3
```

`1 + 2` is an expression.
It shows how to calculate a value.
`3` is the value produced by the expression.
"Evaluation" means calculating the expression to get its value.

Similarly, GtkExpression is a way to get a value.
You obtain the value by evaluating the expression.

## Constant Expression

A constant expression (GtkConstantExpression) provides a constant value or instance when it is evaluated.

```c
  GValue value = G_VALUE_INIT;
  expression = gtk_constant_expression_new (G_TYPE_INT, 100);
  gtk_expression_evaluate (expression, NULL, &value);
```

- GtkExpression uses GValue to hold a value.
GValue is a structure and container that holds both a type and a value.
First, it must be initialized with `G_VALUE_INIT`.
Note that `value` here is a structure itself, not a pointer to a structure.
- A constant expression is created with the `gtk_constant_expression_new ()` function.
The parameters of this function are a type (GType) and a constant value (or instance).
`G_TYPE_INT` is the integer type registered in the GType system.
Common types are shown in the table below.
- `gtk_expression_evaluate ()` evaluates the expression.
It takes three arguments: the expression to evaluate, the `this` instance, and a pointer to a GValue where the result will be stored.
Because a `this` instance is not needed for constant expressions, the second argument is `NULL`.
`gtk_expression_evaluate ()` returns `TRUE` if it evaluates the expression successfully, and `FALSE` otherwise.
- If it returns `TRUE`, the GValue (`value`) holds the resulting `int` value from the expression.

|GType            |C type|type name |notes                   |
|:----------------|:-----|:---------|:-----------------------|
|`G_TYPE_CHAR`    |char  |gchar     |                        |
|`G_TYPE_BOOLEAN` |int   |gboolean  |                        |
|`G_TYPE_INT`     |int   |gint      |                        |
|`G_TYPE_FLOAT`   |float |gfloat    |                        |
|`G_TYPE_DOUBLE`  |double|gdouble   |                        |
|`G_TYPE_POINTER` |void *|gpointer  |general pointer         |
|`G_TYPE_STRING`  |char *|gchararray|null-terminated C string|
|`G_TYPE_OBJECT`  |      |GObject   |                        |
|`GTK_TYPE_WINDOW`|      |GtkWindow |                        |


A sample program, `exp_constant_simple.c`, is in the [src/expression](../src/expression/) directory.

```c
#include <gtk/gtk.h>

int
main (int argc, char **argv) {
  GtkExpression *expression;
  GValue value = G_VALUE_INIT;

  /* Create an expression */
  expression = gtk_constant_expression_new (G_TYPE_INT, 100);
  /* Evaluate the expression */
  if (gtk_expression_evaluate (expression, NULL, &value)) {
    g_print ("The value is %d.\n", g_value_get_int (&value));
    g_value_unset (&value);
  } else
    g_print ("The constant expression wasn't evaluated correctly.\n");
  gtk_expression_unref (expression);

  return 0;
}
```

- 9: Creates a constant expression that holds the `int` value `100`. The variable `expression` points to the expression.
- 11-15: Evaluates the expression. If it succeeds, it prints the value to standard output and unsets the GValue. Otherwise, it prints an error message.
- 16: Releases the expression.

A constant expression is typically used to pass a constant value or instance to another expression.

## Property Expression

A property expression (GtkPropertyExpression) looks up a property on a GObject instance.
For example, you can create a property expression that refers to the "label" property of a GtkLabel object like this:

```c
expression = gtk_property_expression_new (GTK_TYPE_LABEL, another_expression, "label");
```

The second parameter, `another_expression`, can be one of the following:

- Another expression that produces a GtkLabel instance when evaluated.
- `NULL`. When `NULL` is given, the GtkLabel instance will be provided later when the expression is evaluated.
That instance is called the `this` object.

For example:

```c
label = gtk_label_new ("Hello");
another_expression = gtk_constant_expression_new (GTK_TYPE_LABEL, label);
expression = gtk_property_expression_new (GTK_TYPE_LABEL, another_expression, "label");
```

When `expression` is evaluated, its second argument (`another_expression`) is evaluated first.
The value of `another_expression` is `label` (the GtkLabel instance).
Next, `expression` looks up the "label" property of that GtkLabel, which evaluates to "Hello".

In the example above, the second argument of `gtk_property_expression_new ()` is `another_expression`.
However, if the second argument is `NULL`, the `this` instance passed to `gtk_expression_evaluate ()` is used instead.

Here is a simple example program, `exp_property_simple.c`, in the [src/expression](../src/expression/) directory.

```c
#include <gtk/gtk.h>

int
main (int argc, char **argv) {
  GtkWidget *label;
  GtkExpression *expression;
  GValue value = G_VALUE_INIT;

  gtk_init ();
  label = gtk_label_new ("Hello world.");
  g_object_ref_sink (label);
  /* Create an expression */
  expression = gtk_property_expression_new (GTK_TYPE_LABEL, NULL, "label");
  /* Evaluate the expression */
  if (gtk_expression_evaluate (expression, label, &value)) {
    g_print ("The value is %s.\n", g_value_get_string (&value));
    g_value_unset (&value);
  } else
    g_print ("The property expression wasn't evaluated correctly.\n");
  gtk_expression_unref (expression);
  g_object_unref (label);

  return 0;
}
```

- 9-11: `gtk_init ()` initializes the GTK toolkit.
(This is usually not needed in full applications because the default GtkApplication startup handler calls it automatically.)
A GtkLabel instance is created with the text`"Hello world.`, and its floating reference is converted into an ordinary reference with `g_object_ref_sink`.
- 13: Creates a property expression that looks up the "label" property of a GtkLabel instance.
No instance is specified at creation time because the second argument is `NULL`.
The expression simply knows how to retrieve the property once a GtkLabel instance is given.
- 15-19: `gtk_expression_evaluate ()` evaluates the expression using `label` as the `this` instance.
The result is stored in `value`.
`g_value_get_string ()` retrieves the string from the GValue.
Because the string is owned by the GValue, you must not free it yourself; calling `g_value_unset ()` frees the string inside the GValue.
- 20-21: Releases the expression and the GtkLabel instance.

If you pass another expression (instead of `NULL`) as the second argument to `gtk_property_expression_new ()`, the newly created property expression takes ownership of that inner expression.
Therefore, when you no longer need them, you only need to unref the outer property expression, and it will automatically release the inner expression.

## Closure Expression

A closure expression calls a closure when it is evaluated.
A closure is a generic representation of a callback.
For more details on closures, see [GObject API Reference -- GClosure](https://docs.gtk.org/gobject/struct.Closure.html).
You can also find simple closure example files, `closure.c` and `closure_each.c`, in the [src/expression](../src/expression/) directory.

There are two types of closure expressions: GtkCClosureExpression and GtkClosureExpression.
They correspond to GCClosure and GClosure, respectively.
When programming in C, GtkCClosureExpression and GCClosure are the standard choice.

A C closure expression is created with `gtk_cclosure_expression_new ()`:

```c
GtkExpression *
gtk_cclosure_expression_new (GType value_type,
                             GClosureMarshal marshal,
                             guint n_params,
                             GtkExpression **params,
                             GCallback callback_func,
                             gpointer user_data,
                             GClosureNotify user_destroy);
```

- `value_type`: The GType of the value returned when the expression is evaluated.
- `marshal`: A marshaller function.
You can pass `NULL` here.
If it is `NULL`, `g_cclosure_marshal_generic ()` is used, which is a generic marshaller implemented with `libffi`.
- `n_params`: The number of parameter expressions.
- `params`: An array of pointers to GtkExpression instances.
When the closure expression is evaluated, each expression in `params` is evaluated first, and the resulting values are passed as arguments to `callback_func`.
Note that `gtk_cclosure_expression_new ()` takes ownership of the expressions in `params`.
- `callback_func`: The callback function to call. It receives the `this` object as its first argument, followed by the evaluated `params`, and `user_data` at the end.
For example, if `n_params` is 3 (and `user_data` is `NULL`), the callback function takes 4 arguments: the `this` object and the 3 parameters.
- `user_data`: Optional user data passed to the closure, similar to `user_data` in `g_signal_connect ()`.
Pass `NULL` if you do not need it.
- `user_destroy`: A destroy notify function called to free `user_data` when the expression is destroyed.
If `user_data` is `NULL`, pass `NULL` here as well.

Callback functions have the following signature:

```
return-type
callback (this, param1, param2, ... , user_data)
```

For example:

```c
int
callback (GObject *object, int x, const char *s, gpointer user_data)
```

The following program is `exp_closure_simple.c` in `/src/expression`.

```c
#include <stdio.h>
#include <gtk/gtk.h>

static int
calc (GtkLabel *label, gpointer user_data) { /* this object, user data */
  const char *s;
  int i = 0, j = 0;

  s = gtk_label_get_text (label); /* s is owned by the label. */
  sscanf (s, "%d+%d", &i, &j);
  return i + j;
}

int
main (void) {
  GtkExpression *expression;
  GValue value = G_VALUE_INIT;
  GtkLabel *label;

  gtk_init ();
  label = GTK_LABEL (gtk_label_new ("123+456"));
  g_object_ref_sink (label);
  expression = gtk_cclosure_expression_new (G_TYPE_INT, NULL, 0, NULL,
                 G_CALLBACK (calc), NULL, NULL);
  if (gtk_expression_evaluate (expression, label, &value)) { /* 'this' object is the label. */
    g_print ("%d\n", g_value_get_int (&value));
    g_value_unset (&value);
  } else
    g_print ("The closure expression wasn't evaluated correctly.\n");
  gtk_expression_unref (expression);
  g_object_unref (label);

  return 0;
}
```

- 4-12: The callback function `calc`.
It takes only one parameter: the `this` object, which is a GtkLabel whose text is assumed to have the form `"(number)+(number)"`.
- 9-11: Reads two integers from the label text and returns their sum.
This is a simple example of closure expressions, so error handling is omitted.
- 20: `gtk_init ()` initializes GTK, which is required before using `GtkLabel`.
- 21-22: Creates a `GtkLabel` instance with the text `"123+456"` and converts its floating reference into an ordinary reference.
- 23-24: Creates a closure expression whose return type is `G_TYPE_INT`.
Because it has no parameter expressions (`n_params` is `0`), the callback function `calc` receives only the `this` object (`label`).
- 25-29: Evaluates the expression with `label` as the `this` object.
If evaluation succeeds, it prints `579` (the sum of `123+456`) and unsets `value`.
Otherwise, it prints an error message.
- 30-31: Releases the expression and the label.

Closure expressions are more flexible than other types of expressions because you can write custom logic in your own callback function.

## GtkExpressionWatch

GtkExpressionWatch is a structure (not a GObject) that monitors a GtkExpression for changes.
Two functions create a GtkExpressionWatch: `gtk_expression_bind ()` and `gtk_expression_watch ()`.

### The `gtk_expression_bind` Function

This function binds a property of a target object to an expression.
Whenever the value of the expression changes, the target property is updated automatically.

```c
GtkExpressionWatch*
gtk_expression_bind (
  GtkExpression* self,
  GObject* target,
  const char* property,
  GObject* this_
)
```

`gtk_expression_bind ()` takes ownership of the expression (`self`).
Therefore, you usually do not need to call `gtk_expression_unref ()` yourself.
If you want to keep your own reference to the expression, call `gtk_expression_ref ()` before calling `gtk_expression_bind ()`, and unref it when you no longer need it.

An example using `exp_bind.c` and `exp_bind.ui` can be found in the [/src/expression](../src/expression/) directory.

![exp\_bind](/src/images/exp_bind.png)

The window contains a label and a scale.
When you move the slider to the right, the scale value increases, and the number on the label increases accordingly.
When you move it to the left, the number on the label decreases.
The label text is bound to the scale's value via its GtkAdjustment.

```xml
<?xml version="1.0" encoding="UTF-8"?>
<interface>
  <object class="GtkApplicationWindow" id="win">
    <property name="default-width">600</property>
    <child>
      <object class="GtkBox">
        <property name="orientation">vertical</property>
        <child>
          <object class="GtkLabel" id="label">
            <property name="label">10</property>
          </object>
        </child>
        <child>
          <object class="GtkScale">
            <property name="adjustment">
              <object class="GtkAdjustment" id="adjustment">
                <property name="upper">20.0</property>
                <property name="lower">0.0</property>
                <property name="value">10.0</property>
                <property name="step-increment">1.0</property>
                <property name="page-increment">5.0</property>
                <property name="page-size">0.0</property>
              </object>
            </property>
            <property name="digits">0</property>
            <property name="draw-value">true</property>
            <property name="has-origin">true</property>
            <property name="round-digits">0</property>
          </object>
        </child>
      </object>
    </child>
  </object>
</interface>
```

The UI file defines the following widget hierarchy:

```
GtkApplicationWindow (win) -- GtkBox -+- GtkLabel (label)
                                      +- GtkScale
```

Five GtkScale properties are defined:

- `adjustment`: A GtkAdjustment object with the following properties:
  - `upper` and `lower`: The maximum and minimum values of the scale.
  - `value`: The current value of the scale.
  - `step-increment` and `page-increment`: The amount the value changes when the user presses the arrow keys or Page Up/Down keys, respectively.
  - `page-size`: Set to zero when the adjustment is used with a GtkScale.
- `digits`: The number of decimal places displayed in the value.
- `draw-value`: Whether the current numeric value is displayed next to the slider.
- `has-origin`: Whether the scale highlights the bar between the origin and the current position.
- `round-digits`: The number of decimal places to round the value to when the slider moves. Setting it to `0` restricts the slider to integer values.

```c
#include <gtk/gtk.h>

static int
f2i (GObject *object, double d, gpointer user_data) {
  return (int) d;
}

static gboolean
close_request_cb (GtkWindow *win, gpointer user_data) {
  GtkExpressionWatch *watch = user_data;

  gtk_expression_watch_unwatch (watch);
  return FALSE;
}

static void
app_activate (GApplication *application) {
  GtkApplication *app = GTK_APPLICATION (application);
  GtkBuilder *build;
  GtkWidget *win, *label;
  GtkAdjustment *adjustment;
  GtkExpression *expression, *params[1];
  GtkExpressionWatch *watch;

  /* Builds a window with exp_bind.ui resource */
  build = gtk_builder_new_from_resource ("/com/github/ToshioCP/exp/exp_bind.ui");
  win = GTK_WIDGET (gtk_builder_get_object (build, "win"));
  label = GTK_WIDGET (gtk_builder_get_object (build, "label"));
  adjustment = GTK_ADJUSTMENT (gtk_builder_get_object (build, "adjustment"));
  gtk_window_set_application (GTK_WINDOW (win), app);
  g_object_unref (build);

  /* GtkExpressionWatch */
  params[0] = gtk_property_expression_new (GTK_TYPE_ADJUSTMENT, NULL, "value");
  expression = gtk_cclosure_expression_new (G_TYPE_INT, NULL, 1, params, G_CALLBACK (f2i), NULL, NULL);
  watch = gtk_expression_bind (expression, label, "label", adjustment); /* watch takes the ownership of the expression. */
  g_signal_connect (win, "close-request", G_CALLBACK (close_request_cb), watch);

  gtk_window_present (GTK_WINDOW (win));
}

#define APPLICATION_ID "com.github.ToshioCP.exp_bind"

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
```

Here are the key points of the program:

- 34-35: Defines two expressions: a property expression and a closure expression.
The property expression looks up the "value" property of the GtkAdjustment instance (`adjustment`).
The closure expression uses `f2i` to convert that `double` value into an `int`.
- 36: `gtk_expression_bind ()` binds the "label" property of `label` (GtkLabel) to the integer returned by the closure expression, using `adjustment` as the `this` object.
Note that GValue automatically converts the `int` result into a string for the "label" property.
`gtk_expression_bind ()` returns a GtkExpressionWatch pointer, and the binding remains active while the watch exists.
When the window is being destroyed, we should stop the watch beforehand so that it does not try to update widgets that are in the middle of being destroyed.
- 37: Connects the "close-request" signal on the window to `close_request_cb ()`, passing `watch` as `user_data`.
This signal is emitted right before the window closes, making it a safe place to stop the watch.
- 8-14: In `close_request_cb ()`, `gtk_expression_watch_unwatch (watch)` stops watching the expression and releases it.

When you simply want to keep a property synchronized with an expression, `gtk_expression_bind ()` is the best choice.

### The `gtk_expression_watch` Function

```c
GtkExpressionWatch*
gtk_expression_watch (
  GtkExpression* self,
  GObject* this_,
  GtkExpressionNotify notify,
  gpointer user_data,
  GDestroyNotify user_destroy
)
```

Unlike `gtk_expression_bind ()`, `gtk_expression_watchc()` does **not** take ownership of the expression (`self`).
You must release the expression yourself with `gtk_expression_unrefc()` when it is no longer needed.

`gtk_expression_watch ()` creates a `GtkExpressionWatch` structure and calls the `notify` callback whenever the value of the expression changes.
You can pass custom data via `user_data` and a cleanup function via `user_destroy` (or `NULL` if neither is needed).

The `notify` callback has the following signature:

```c
void
notify (
  gpointer user_data
)
```

Use `gtk_expression_watch ()` when you want to run custom code whenever an expression's value changes.
If you only need to update an object's property, use `gtk_expression_bind ()` instead.

The sample program `exp_watch.c` in the [src/expression](../src/expression/) directory prints the width of the window to standard output whenever you resize the window.

![exp\_watch](/src/images/exp_watch.png)

```c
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
```

- 3-6: Defines the `watch_data` structure to hold pointers to both the GtkExpression and the GtkExpressionWatch, so we can pass them as `user_data` to callbacks without using global variables.
- 8-17: The `notify` callback calls `gtk_expression_watch_evaluate ()` on `data->watch` to get the current value of the watched expression, prints the width to standard output, and unsets the GValue.
The callback is also invoked once when the window is being destroyed.
At that point the `this` object is already gone, so the evaluation fails and nothing is printed.
This is expected behavior, so the failure is silently ignored.
- 19-24: The `data_free` callback is called when the GtkExpressionWatch is destroyed, for example, when the window is destroyed or `gtk_expression_watch_unwatch ()` is called.
It releases `data->expression` (GtkExpression) and `data`.
- 33-35: Allocates a `watch_data` structure, creates a property expression that looks up the "default-width" property of a GtkWindow, and creates a watch for the expression with `win` as the `this` object.
Whenever the window's default width changes (for example, when the user resizes the window), the `notify` callback is invoked with data as `user_data`.

## GtkExpression in UI Files

GtkBuilder supports GtkExpression in UI files through four XML tags:

- `<constant>`: Creates a constant expression.
The `type` attribute specifies the `GType` name of the value (if omitted, it is assumed to be an object).
The text content of the tag is the constant value.
- `<lookup>`: Creates a property expression.
The `type` attribute specifies the object type, and the `name` attribute specifies the property name.
The tag's content is an inner expression or the ID of the object whose property is looked up.
If the tag is empty, the `this` object is used.
- `<closure>`: Creates a closure expression.
The `type` attribute specifies the return type, and the `function` attribute specifies the callback function name.
Child tags inside `<closure>` serve as parameter expressions passed to the callback.
- `<binding>`: Binds a property of an `<object>` to an expression.
The `name` attribute specifies the property name to bind, and the child tag inside `<binding>` is the expression.

```xml
<constant type="gchararray">Hello world</constant>
<lookup name="label" type="GtkLabel">label</lookup>
<closure type="gint" function="callback_function"></closure>
<binding name="label">
  <lookup name="default-width">win</lookup>
</binding>
```

These tags are frequently used with GtkBuilderListItemFactory:

```xml
<interface>
  <template class="GtkListItem">
    <property name="child">
      <object class="GtkLabel">
        <binding name="label">
          <lookup name="string" type="GtkStringObject">
            <lookup name="item">GtkListItem</lookup>
          </lookup>
        </binding>
      </object>
    </property>
  </template>
</interface>
```

GtkBuilderListItemFactory uses GtkBuilder to set up each GtkListItem from this XML template.
In the XML above, `GtkListItem` (line 7) refers to the instance of the template being built, which acts as the `this` object for the expressions.
For more background on `this` objects in list items, see the [GTK Development Blog](https://blogs.gnome.org/gtk/2020/09/05/a-primer-on-gtklistview/).

When GtkBuilder encounters a `<binding>` tag, it calls `gtk_expression_bind` and determines the `this` object according to the following rules:

1. If the `<binding>` tag has an `object` attribute, that specified object becomes the `this` object.
2. Otherwise, if `GtkBuilder` has a current template object (`current_object`), that object becomes the `this` object.
This is why the GtkListItem instance becomes the `this` object when GtkBuilderListItemFactory builds a list item from a `<template class="GtkListItem">`.
3. Otherwise, the target `<object>` that contains the `<binding>` tag becomes the `this` object.

(Note: The official GTK 4 documentation does not explain in detail how the `this` object is chosen in UI files.
The rules above are based on inspecting the GTK 4 source code (`gtk/gtkbuilder.c`).
If you find any inaccuracies, please let me know.)

A complete example using `exp.c` and `exp.ui` is in the [src/expression](../src/expression/) directory.
The UI file demonstrates the `<lookup>`, `<closure>`, and `<binding>` tags (`<constant>` is not used here, as it is needed less often in UI files).

![exp.c](/src/images/exp.png)

When you resize the window, its current width and height are shown in the window title.
When you type text into the entry field, the same text appears on the label above it.

Here is `exp.ui`:

```xml
<?xml version="1.0" encoding="UTF-8"?>
<interface>
  <object class="GtkApplicationWindow" id="win">
    <binding name="title">
      <closure type="gchararray" function="set_title">
        <lookup name="default-width" type="GtkWindow"></lookup>
        <lookup name="default-height" type="GtkWindow"></lookup>
      </closure>
    </binding>
    <property name="default-width">600</property>
    <property name="default-height">400</property>
    <child>
      <object class="GtkBox">
        <property name="orientation">vertical</property>
        <child>
          <object class="GtkLabel">
            <binding name="label">
              <lookup name="text" type="GtkEntryBuffer">
                buffer
              </lookup>
            </binding>
          </object>
        </child>
        <child>
          <object class="GtkEntry">
            <property name="buffer">
              <object class="GtkEntryBuffer" id="buffer"></object>
            </property>
          </object>
        </child>
      </object>
    </child>
  </object>
</interface>
```

- 4-9: Binds the "title" property of the main window (`win`) to a closure expression.
The callback function `set_title` is defined in `exp.c` and returns a string (`type="gchararray"`).
Two `<lookup>` child tags pass the window's "default-width" and "default-height" properties as arguments to `set_title`.
Because the `<lookup>` tags are empty, they use the `this` object, which is `win` (the target object containing the `<binding>` tag, following rule 3 above).
- 17-21: Binds the "label" property of the GtkLabel to the "text" property of `buffer` (the GtkEntryBuffer defined on line 26).
Whenever the user types in the GtkEntry, the label updates automatically.

Here is `exp.c`:

```c
#include <gtk/gtk.h>

char *
set_title (GtkWidget *win, int width, int height) {
  return g_strdup_printf ("%d x %d", width, height);
}

static void
app_activate (GApplication *application) {
  GtkApplication *app = GTK_APPLICATION (application);
  GtkBuilder *build;
  GtkWidget *win;

  build = gtk_builder_new_from_resource ("/com/github/ToshioCP/exp/exp.ui");
  win = GTK_WIDGET (gtk_builder_get_object (build, "win"));
  gtk_window_set_application (GTK_WINDOW (win), app);
  g_object_unref (build);

  gtk_window_present (GTK_WINDOW (win));
}

#define APPLICATION_ID "com.github.ToshioCP.exp"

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
```

- 3-6: The callback function `set_title`.
It receives the `this` object (`win`), width, and height, and returns a newly allocated string `"<width> x <height>"` using `g_strdup_printf`.
(GObject's generic marshaller (`g_cclosure_marshal_generic`) takes ownership of the returned string and frees it automatically, so it does not cause a memory leak).
Note that `set_title` must **not** be declared `static`, because GtkBuilder looks up the function symbol dynamically at runtime.

The C source file is very compact because all the property bindings are handled declaratively in `exp.ui`.

## Conversion Between GValues

When you bind two properties that have different types, GValue automatically converts the value if the types are compatible.
For example, suppose you bind a GtkLabel's "label" property (which expects a string) directly to a window's "default-width" property (which is an `int`):

```xml
<object class="GtkLabel">
  <binding name="label">
    <lookup name="default-width">
      win
    </lookup>
  </binding>
</object>
```

The expression created by `<lookup>` produces an `int`-type `GValue`, while the "label" property holds a string-type GValue.
When one GValue is copied to another, GLib converts the type automatically whenever possible.
So if the current width is `100`, the integer `100` is automatically converted to the string `"100"`.

The same automatic conversion also happens when you copy properties using `g_object_get` and `g_object_set`.

## meson.build

All source files for this section are in the [src/expression](../src/expression/) directory.
You can build all the programs at once with Meson and Ninja:

```
$ cd src/expression
$ meson setup _build
$ ninja -C _build
```

For example, to run `exp` (built from `exp.c`), execute `_build/exp`.
You can run the other executables in the same way.

Note that `export_dynamic: true` is specified in `meson.build`.
This exports the program's global symbols (such as `set_title` in `exp.c`) so that GtkBuilder can find callback functions referenced in `.ui` files at runtime.

Here is `meson.build`:

```
project('exp', 'c')

gtkdep = dependency('gtk4')

gnome=import('gnome')
resources = gnome.compile_resources('resources','exp.gresource.xml')

sourcefiles=files('exp.c')

executable('exp', sourcefiles, resources, dependencies: gtkdep, export_dynamic: true, install: false)
executable('exp_constant', 'exp_constant.c', dependencies: gtkdep, export_dynamic: true, install: false)
executable('exp_constant_simple', 'exp_constant_simple.c', dependencies: gtkdep, export_dynamic: true, install: false)
executable('exp_property_simple', 'exp_property_simple.c', dependencies: gtkdep, export_dynamic: true, install: false)
executable('closure', 'closure.c', dependencies: gtkdep, export_dynamic: true, install: false)
executable('closure_each', 'closure_each.c', dependencies: gtkdep, export_dynamic: true, install: false)
executable('exp_closure_simple', 'exp_closure_simple.c', dependencies: gtkdep, export_dynamic: true, install: false)
executable('exp_bind', 'exp_bind.c', resources, dependencies: gtkdep, export_dynamic: true, install: false)
executable('exp_watch', 'exp_watch.c', dependencies: gtkdep, export_dynamic: true, install: false)
executable('exp_test', 'exp_test.c', resources, dependencies: gtkdep, export_dynamic: true, install: false)
```

Up: [README.md](../README.md),  Prev: [Section 33](sec33.md), Next: [Section 35](sec35.md)
