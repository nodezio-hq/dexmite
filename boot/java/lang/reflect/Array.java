package java.lang.reflect;
public final class Array {
  private static native Object make(Class<?> c, int n);
  public static Object newInstance(Class<?> c, int n) { return make(c, n); }
  /** The DEX compiler emits this call for every new T[a][b]. */
  public static Object newInstance(Class<?> c, int[] dims) { return build(c, dims, 0); }
  private static Object build(Class<?> c, int[] dims, int at) {
    if (at == dims.length - 1)
      return make(c, dims[at]);
    Class<?> k = c;
    for (int i = at + 1; i < dims.length; i++) k = make(k, 0).getClass();
    Object[] a = (Object[]) make(k, dims[at]);
    for (int i = 0; i < a.length; i++) a[i] = build(c, dims, at + 1);
    return a;
  }
}
