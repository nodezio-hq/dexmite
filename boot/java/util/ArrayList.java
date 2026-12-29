package java.util;
@SuppressWarnings({"unchecked"})
public class ArrayList<E> extends AbstractCollection<E> implements List<E> {
  private Object[] a;
  private int n;
  public ArrayList() { a = new Object[10]; }
  public ArrayList(int cap) { a = new Object[cap]; }
  public ArrayList(Collection<? extends E> c) {
    a = c.toArray();
    n = a.length;
  }
  private void chk(int i, int max) {
    if (i < 0 || i >= max)
      throw new IndexOutOfBoundsException("Index " + i + " out of bounds for length " + n);
  }
  private void room() {
    if (n == a.length) {
      Object[] b = new Object[n + (n >> 1) + 4];
      System.arraycopy(a, 0, b, 0, n);
      a = b;
    }
  }
  public int size() { return n; }
  public E get(int i) {
    chk(i, n);
    return (E) a[i];
  }
  public E set(int i, E e) {
    chk(i, n);
    E o = (E) a[i];
    a[i] = e;
    return o;
  }
  public boolean add(E e) {
    room();
    a[n++] = e;
    return true;
  }
  public void add(int i, E e) {
    chk(i, n + 1);
    room();
    System.arraycopy(a, i, a, i + 1, n - i);
    a[i] = e;
    n++;
  }
  public E remove(int i) {
    chk(i, n);
    E o = (E) a[i];
    System.arraycopy(a, i + 1, a, i, n - i - 1);
    a[--n] = null;
    return o;
  }
  public boolean remove(Object o) {
    int i = indexOf(o);
    if (i < 0)
      return false;
    remove(i);
    return true;
  }
  public int indexOf(Object o) {
    for (int i = 0; i < n; i++)
      if (Objects.equals(o, a[i]))
        return i;
    return -1;
  }
  public boolean contains(Object o) { return indexOf(o) >= 0; }
  public void clear() {
    for (int i = 0; i < n; i++) a[i] = null;
    n = 0;
  }
  public Iterator<E> iterator() {
    return new Iterator<E>() {
      int i;
      public boolean hasNext() { return i < n; }
      public E next() {
        if (i >= n)
          throw new NoSuchElementException();
        return get(i++);
      }
      public void remove() { ArrayList.this.remove(--i); }
    };
  }
  public boolean equals(Object o) {
    if (!(o instanceof List))
      return false;
    List<?> l = (List<?>) o;
    if (l.size() != n)
      return false;
    for (int i = 0; i < n; i++)
      if (!Objects.equals(a[i], l.get(i)))
        return false;
    return true;
  }
  public int hashCode() {
    int h = 1;
    for (int i = 0; i < n; i++) h = 31 * h + (a[i] == null ? 0 : a[i].hashCode());
    return h;
  }
}
