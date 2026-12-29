package java.util;
@SuppressWarnings({"unchecked", "rawtypes"})
public class HashMap<K, V> implements Map<K, V> {
  static class Node<K, V> implements Map.Entry<K, V> {
    final int h;
    final K k;
    V v;
    Node<K, V> next;
    Node(int h, K k, V v) {
      this.h = h;
      this.k = k;
      this.v = v;
    }
    public K getKey() { return k; }
    public V getValue() { return v; }
    public V setValue(V x) {
      V o = v;
      v = x;
      return o;
    }
    public String toString() { return k + "=" + v; }
  }
  private Node<K, V>[] t = new Node[16];
  private int n;
  private static int h(Object k) {
    if (k == null)
      return 0;
    int h = k.hashCode();
    return h ^ h >>> 16;
  }
  private Node<K, V> find(Object k) {
    int h = h(k);
    for (Node<K, V> e = t[h & t.length - 1]; e != null; e = e.next)
      if (e.h == h && Objects.equals(k, e.k))
        return e;
    return null;
  }
  private static <K, V> void link(Node<K, V>[] t, Node<K, V> e) {
    int i = e.h & t.length - 1;
    e.next = null;
    if (t[i] == null)
      t[i] = e;
    else {
      Node<K, V> p = t[i];
      while (p.next != null) p = p.next;
      p.next = e;
    }
  }
  public int size() { return n; }
  public boolean isEmpty() { return n == 0; }
  public V get(Object k) {
    Node<K, V> e = find(k);
    return e == null ? null : e.v;
  }
  public boolean containsKey(Object k) { return find(k) != null; }
  public V put(K k, V v) {
    Node<K, V> e = find(k);
    if (e != null)
      return e.setValue(v);
    link(t, new Node<K, V>(h(k), k, v));
    if (++n > t.length * 3 / 4) {
      Node<K, V>[] o = t;
      t = new Node[o.length * 2];
      for (int i = 0; i < o.length; i++)
        for (Node<K, V> x = o[i], y; x != null; x = y) {
          y = x.next;
          link(t, x);
        }
    }
    return null;
  }
  public V remove(Object k) {
    int h = h(k), i = h & t.length - 1;
    for (Node<K, V> e = t[i], p = null; e != null; p = e, e = e.next)
      if (e.h == h && Objects.equals(k, e.k)) {
        if (p == null)
          t[i] = e.next;
        else
          p.next = e.next;
        n--;
        return e.v;
      }
    return null;
  }
  public void clear() {
    t = new Node[16];
    n = 0;
  }
  private class Itr implements Iterator {
    int kind, i;
    Node<K, V> nx, cur;
    Itr(int k) {
      kind = k;
      adv();
    }
    void adv() {
      while (nx == null && i < t.length) nx = t[i++];
    }
    public boolean hasNext() { return nx != null; }
    public Object next() {
      if (nx == null)
        throw new NoSuchElementException();
      cur = nx;
      nx = nx.next;
      adv();
      return kind == 0 ? cur.k : kind == 1 ? cur.v : cur;
    }
    public void remove() { HashMap.this.remove(cur.k); }
  }
  private class Vals extends AbstractCollection {
    final int kind;
    Vals(int k) { kind = k; }
    public int size() { return n; }
    public Iterator iterator() { return new Itr(kind); }
  }
  private class Keys extends Vals implements Set {
    Keys(int k) { super(k); }
    public boolean contains(Object o) { return kind == 0 ? containsKey(o) : super.contains(o); }
  }
  public Set<K> keySet() { return new Keys(0); }
  public Collection<V> values() { return new Vals(1); }
  public Set<Map.Entry<K, V>> entrySet() { return new Keys(2); }
  public String toString() {
    StringBuilder b = new StringBuilder("{");
    boolean f = true;
    for (Map.Entry<K, V> e : entrySet()) {
      if (!f)
        b.append(", ");
      f = false;
      b.append(e);
    }
    return b.append('}').toString();
  }
}
