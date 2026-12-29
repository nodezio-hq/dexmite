package java.util;
@SuppressWarnings({"unchecked"})
public final class Arrays {
  public static <T> void sort(T[] a, Comparator<? super T> c) {
    msort(a, new Object[a.length], 0, a.length, (Comparator<Object>) c);
  }
  public static void sort(Object[] a) { msort(a, new Object[a.length], 0, a.length, null); }
  private static void msort(Object[] a, Object[] t, int lo, int hi, Comparator<Object> c) {
    if (hi - lo < 2)
      return;
    int m = (lo + hi) >>> 1;
    msort(a, t, lo, m, c);
    msort(a, t, m, hi, c);
    System.arraycopy(a, lo, t, lo, hi - lo);
    for (int i = lo, j = m, k = lo; k < hi; k++) {
      boolean left = j >= hi
          || i < m && (c != null ? c.compare(t[i], t[j]) : ((Comparable<Object>) t[i]).compareTo(t[j])) <= 0;
      a[k] = left ? t[i++] : t[j++];
    }
  }
  public static void sort(int[] a) {
    for (int s = a.length / 2 - 1; s >= 0; s--) sift(a, s, a.length);
    for (int e = a.length - 1; e > 0; e--) {
      int x = a[0];
      a[0] = a[e];
      a[e] = x;
      sift(a, 0, e);
    }
  }
  private static void sift(int[] a, int i, int n) {
    int v = a[i];
    for (int c; (c = 2 * i + 1) < n; i = c) {
      if (c + 1 < n && a[c + 1] > a[c])
        c++;
      if (a[c] <= v)
        break;
      a[i] = a[c];
    }
    a[i] = v;
  }
  public static void fill(int[] a, int v) {
    for (int i = 0; i < a.length; i++) a[i] = v;
  }
  public static void fill(boolean[] a, boolean v) {
    for (int i = 0; i < a.length; i++) a[i] = v;
  }
  public static void fill(Object[] a, Object v) {
    for (int i = 0; i < a.length; i++) a[i] = v;
  }
  public static int[] copyOf(int[] a, int n) {
    int[] b = new int[n];
    System.arraycopy(a, 0, b, 0, Math.min(n, a.length));
    return b;
  }
  public static <T> List<T> asList(T... a) {
    ArrayList<T> l = new ArrayList<T>(a.length);
    for (T t : a) l.add(t);
    return l;
  }
  public static String toString(int[] a) {
    if (a == null)
      return "null";
    StringBuilder b = new StringBuilder("[");
    for (int i = 0; i < a.length; i++) {
      if (i > 0)
        b.append(", ");
      b.append(a[i]);
    }
    return b.append(']').toString();
  }
  public static String toString(Object[] a) { return a == null ? "null" : asList(a).toString(); }
}
