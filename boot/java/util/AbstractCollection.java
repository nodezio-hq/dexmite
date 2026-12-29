package java.util;
public abstract class AbstractCollection<E> implements Collection<E> {
  public boolean isEmpty() { return size() == 0; }
  public boolean contains(Object o) {
    for (E e : this)
      if (Objects.equals(o, e))
        return true;
    return false;
  }
  public boolean add(E e) { throw new UnsupportedOperationException(); }
  public boolean remove(Object o) {
    Iterator<E> i = iterator();
    while (i.hasNext())
      if (Objects.equals(o, i.next())) {
        i.remove();
        return true;
      }
    return false;
  }
  public void clear() {
    Iterator<E> i = iterator();
    while (i.hasNext()) {
      i.next();
      i.remove();
    }
  }
  public boolean addAll(Collection<? extends E> c) {
    boolean r = false;
    for (E e : c) r |= add(e);
    return r;
  }
  public Object[] toArray() {
    Object[] a = new Object[size()];
    int i = 0;
    for (E e : this) a[i++] = e;
    return a;
  }
  @SuppressWarnings({"unchecked"})
  public <T> T[] toArray(T[] a) {
    if (a.length < size())
      throw new UnsupportedOperationException("toArray needs an array of full size for now");
    int i = 0;
    for (E e : this) a[i++] = (T) e;
    if (i < a.length)
      a[i] = null;
    return a;
  }
  public String toString() {
    StringBuilder b = new StringBuilder("[");
    boolean f = true;
    for (E e : this) {
      if (!f)
        b.append(", ");
      f = false;
      b.append(e == this ? "(this Collection)" : String.valueOf(e));
    }
    return b.append(']').toString();
  }
}
