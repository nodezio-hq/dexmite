package java.util;
@SuppressWarnings({"unchecked"})
public final class Collections {
  public static <T extends Comparable<? super T>> void sort(List<T> l) { sort(l, null); }
  public static <T> void sort(List<T> l, Comparator<? super T> c) {
    Object[] a = l.toArray();
    Arrays.sort((T[]) a, c);
    for (int i = 0; i < a.length; i++) l.set(i, (T) a[i]);
  }
  public static void reverse(List<?> l) {
    List<Object> x = (List<Object>) l;
    for (int i = 0, j = x.size() - 1; i < j; i++, j--) x.set(i, x.set(j, x.get(i)));
  }
  public static void shuffle(List<?> l, Random r) {
    List<Object> x = (List<Object>) l;
    for (int i = x.size(); i > 1; i--) {
      int j = r.nextInt(i);
      x.set(i - 1, x.set(j, x.get(i - 1)));
    }
  }
  public static void shuffle(List<?> l) { shuffle(l, new Random()); }
}
