package java.lang;
public final class Class<T> {
  private long ptr; // VM pointer
  public native String getName();
  public native Class<?> getComponentType();
  public String getSimpleName() {
    String n = getName();
    return n.substring(Math.max(n.lastIndexOf('.'), n.lastIndexOf('$')) + 1);
  }
  public String toString() { return "class " + getName(); }
}
