package java.lang;
public final class Short extends Number {
  @SuppressWarnings({"unchecked"})
  public static final Class<Short> TYPE = (Class<Short>) new short[0].getClass().getComponentType();
  private final short v;
  public Short(short s) { v = s; }
  public static Short valueOf(short s) { return new Short(s); }
  public short shortValue() { return v; }
  public int intValue() { return v; }
  public long longValue() { return v; }
  public float floatValue() { return v; }
  public double doubleValue() { return v; }
  public int hashCode() { return v; }
  public boolean equals(Object o) { return o instanceof Short && ((Short) o).v == v; }
  public String toString() { return Integer.toString(v); }
}
