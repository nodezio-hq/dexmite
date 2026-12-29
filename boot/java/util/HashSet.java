package java.util;
public class HashSet<E> extends AbstractCollection<E> implements Set<E> {
  private final HashMap<E, Boolean> m = new HashMap<E, Boolean>();
  public HashSet() {}
  public HashSet(Collection<? extends E> c) { addAll(c); }
  public int size() { return m.size(); }
  public boolean contains(Object o) { return m.containsKey(o); }
  public boolean add(E e) { return m.put(e, Boolean.TRUE) == null; }
  public boolean remove(Object o) { return m.remove(o) != null; }
  public void clear() { m.clear(); }
  public Iterator<E> iterator() { return m.keySet().iterator(); }
}
