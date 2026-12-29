package android.os;
public class Handler {
  private static final class Msg {
    Handler h;
    Runnable r;
    long at;
  }
  private static final java.util.ArrayList<Msg> q = new java.util.ArrayList<Msg>();
  public Handler() {}
  public Handler(Looper l) {}
  public final boolean post(Runnable r) { return postDelayed(r, 0); }
  public final boolean postDelayed(Runnable r, long ms) {
    Msg m = new Msg();
    m.h = this;
    m.r = r;
    m.at = SystemClock.uptimeMillis() + ms;
    int i = q.size();
    while (i > 0 && q.get(i - 1).at > m.at) i--;
    q.add(i, m);
    return true;
  }
  public final void removeCallbacks(Runnable r) {
    for (int i = q.size() - 1; i >= 0; i--)
      if (q.get(i).h == this && q.get(i).r == r)
        q.remove(i);
  }
  public static void drain() {
    long now = SystemClock.uptimeMillis();
    for (int k = q.size(); k > 0 && q.size() > 0 && q.get(0).at <= now; k--) q.remove(0).r.run();
  }
}
