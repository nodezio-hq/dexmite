package java.lang;
public class Throwable {
  private String msg;
  private Throwable cause;
  public Throwable() {}
  public Throwable(String m) { msg = m; }
  public Throwable(String m, Throwable c) {
    msg = m;
    cause = c;
  }
  public Throwable(Throwable c) {
    cause = c;
    msg = c == null ? null : c.toString();
  }
  public String getMessage() { return msg; }
  public String getLocalizedMessage() { return msg; }
  public Throwable getCause() { return cause; }
  public String toString() {
    String m = getMessage();
    return m == null ? getClass().getName() : getClass().getName() + ": " + m;
  }
  public void printStackTrace() {
    System.err.println(toString());
    if (cause != null)
      System.err.println("Caused by: " + cause);
  }
  public final void addSuppressed(Throwable t) {}
}
