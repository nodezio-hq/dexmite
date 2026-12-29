package java.util;
public interface Map<K, V> {
  int size();
  boolean isEmpty();
  V get(Object k);
  V put(K k, V v);
  V remove(Object k);
  boolean containsKey(Object k);
  void clear();
  Set<K> keySet();
  Collection<V> values();
  Set<Entry<K, V>> entrySet();
  default V getOrDefault(Object k, V d) {
    V v = get(k);
    return v != null || containsKey(k) ? v : d;
  }
  interface Entry<K, V> {
    K getKey();
    V getValue();
    V setValue(V v);
  }
}
