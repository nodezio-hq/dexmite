package java.lang;
public final class Byte extends Number {
  @SuppressWarnings({"unchecked"})
  public static final Class<Byte> TYPE = (Class<Byte>) new byte[0].getClass().getComponentType();
  private final byte v;
  public Byte(byte s) { v = s; }
  public static Byte valueOf(byte s) { return new Byte(s); }
  public byte byteValue() { return v; }
  public int intValue() { return v; }
  public long longValue() { return v; }
  public float floatValue() { return v; }
  public double doubleValue() { return v; }
  public int hashCode() { return v; }
  public boolean equals(Object o) { return o instanceof Byte && ((Byte) o).v == v; }
  public String toString() { return Integer.toString(v); }
}
