#include <Python.h>

/*Convert Python list to C double array */
static int pylist_to_carray(PyObject *listObj, double **out_arr, long *out_len) {
    if (!PyList_Check(listObj)) {
        return 0;  // Fail if not list
    }

    long n = PyList_Size(listObj);
    *out_len = n;

    *out_arr = (double *)malloc(n * sizeof(double));
    if (*out_arr == NULL) {
        return 0;
    }

    for (long i = 0; i < n; i++) {
        PyObject *item = PyList_GetItem(listObj, i);
        double v = PyFloat_AsDouble(item);
        (*out_arr)[i] = v;   // Copy to C array
    }

    return 1; // success
}

/* ------------------ MIN TEMPERATURE ---------------------- */
static PyObject* min_temp(PyObject *self, PyObject *args) {
    PyObject *listObj;

    if (!PyArg_ParseTuple(args, "O", &listObj))
        return NULL;

    double *arr;
    long n;

    if (!pylist_to_carray(listObj, &arr, &n))
        return NULL;

    double min = arr[0];
    for (long i = 1; i < n; i++) {
        if (arr[i] < min)
            min = arr[i];
    }

    free(arr);
    return PyFloat_FromDouble(min);
}

/* ------------------ MAX TEMPERATURE ---------------------- */
static PyObject* max_temp(PyObject *self, PyObject *args) {
    PyObject *listObj;

    if (!PyArg_ParseTuple(args, "O", &listObj))
        return NULL;

    double *arr;
    long n;

    if (!pylist_to_carray(listObj, &arr, &n))
        return NULL;

    double max = arr[0];
    for (long i = 1; i < n; i++) {
        if (arr[i] > max)
            max = arr[i];
    }

    free(arr);
    return PyFloat_FromDouble(max);
}

/* ------------------ AVERAGE TEMPERATURE ---------------------- */
static PyObject* avg_temp(PyObject *self, PyObject *args) {
    PyObject *listObj;

    if (!PyArg_ParseTuple(args, "O", &listObj))
        return NULL;

    double *arr;
    long n;

    if (!pylist_to_carray(listObj, &arr, &n))
        return NULL;

    double sum = 0;
    for (long i = 0; i < n; i++)
        sum += arr[i];

    free(arr);
    return PyFloat_FromDouble(sum / n);
}

/* ------------------ VARIANCE (Sample-based: Computes the sample variance for statistical analysis.) ---------------------- */
static PyObject* variance_temp(PyObject *self, PyObject *args) {
    PyObject *listObj;

    if (!PyArg_ParseTuple(args, "O", &listObj))
        return NULL;

    double *arr;
    long n;

    if (!pylist_to_carray(listObj, &arr, &n))
        return NULL;

    double mean = 0;
    for (long i = 0; i < n; i++)
        mean += arr[i];
    mean /= n;

    double sum_sq = 0;
    for (long i = 0; i < n; i++) {
        double diff = arr[i] - mean;
        sum_sq += diff * diff;
    }

    free(arr);

    /* Sample variance uses (n-1) */
    return PyFloat_FromDouble(sum_sq / (n - 1));
}

/* ------------------ COUNT READINGS: returns the total number of readings collected.returns the total number of readings collected ---------------------- */
static PyObject* count_readings(PyObject *self, PyObject *args) {
    PyObject *listObj;

    if (!PyArg_ParseTuple(args, "O", &listObj))
        return NULL;

    long n = PyList_Size(listObj);
    return PyLong_FromLong(n);
}

/* ------------------ METHOD TABLE ------------------------ */
static PyMethodDef TempMethods[] = {
    {"min_temp", min_temp, METH_VARARGS, "Return minimum temperature"},
    {"max_temp", max_temp, METH_VARARGS, "Return maximum temperature"},
    {"avg_temp", avg_temp, METH_VARARGS, "Return average temperature"},
    {"variance_temp", variance_temp, METH_VARARGS, "Return variance of readings"},
    {"count_readings", count_readings, METH_VARARGS, "Return number of readings"},
    {NULL, NULL, 0, NULL}
};

/* ------------------ MODULE DEFINITION ------------------- */
static struct PyModuleDef tempmodule = {
    PyModuleDef_HEAD_INIT,
    "temperature_ext",
    "C Extension for Fast Temperature Statistics",
    -1,
    TempMethods
};

/* ------------------ INIT FUNCTION ------------------------ */
PyMODINIT_FUNC PyInit_temperature_ext(void) {
    return PyModule_Create(&tempmodule);
}

