package bricks;
import android.app.Activity;
import android.content.Context;
import android.graphics.*;
import android.os.*;
import android.view.*;

/** Plays itself until you touch it, then the paddle follows your finger. */
public class BricksActivity extends Activity {
  @Override
  protected void onCreate(Bundle b) {
    super.onCreate(b);
    setContentView(new Game(this));
  }

  static class Game extends View implements Runnable {
    static final int COLS = 6, ROWS = 6, BW = 60, BH = 26, TOP = 84, PADDLE = 84, PY = 580, R = 9;
    static final int[] COLORS = {0xffff5a4f, 0xffff9f43, 0xffffd93d, 0xff3ddc84, 0xff3fa7ff, 0xffb06bff};
    final Handler handler = new Handler(Looper.getMainLooper());
    final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
    final boolean[] alive = new boolean[COLS * ROWS];
    float x, y, vx, vy, px = 180;
    int left, score, lives;
    boolean auto = true, over;
    long last;

    Game(Context c) {
      super(c);
      reset();
      handler.post(this);
    }

    void reset() {
      fill();
      score = 0;
      lives = 3;
      over = false;
      serve();
    }
    void fill() {
      for (int i = 0; i < alive.length; i++) alive[i] = true;
      left = alive.length;
    }
    void serve() {
      x = px;
      y = PY - 40;
      vx = 130;
      vy = -330;
    }

    @Override
    public void run() {
      long now = SystemClock.uptimeMillis();
      float dt = last == 0 ? 0 : Math.min(now - last, 32) / 1000f;
      last = now;
      if (!over) {
        step(dt / 2);
        step(dt / 2);
        invalidate();
      }
      handler.postDelayed(this, 12);
    }
    void step(float dt) {
      x += vx * dt;
      y += vy * dt;
      if (x < R) {
        x = R;
        vx = Math.abs(vx);
      }
      if (x > 360 - R) {
        x = 360 - R;
        vx = -Math.abs(vx);
      }
      if (y < 56 + R) {
        y = 56 + R;
        vy = Math.abs(vy);
      }
      if (auto) {
        float aim = x + (float) Math.sin(y / 40) * 26, d = aim - px, m = 420 * dt;
        move(px + Math.max(-m, Math.min(m, d)));
      }
      if (vy > 0 && y > PY - R && y < PY + 12 && Math.abs(x - px) < PADDLE / 2 + R) {
        y = PY - R;
        vy = -Math.abs(vy);
        vx = (x - px) * 7;
      }
      int c = (int) (x / BW), r = (int) Math.floor((y - TOP) / BH);
      if (r >= 0 && r < ROWS && c >= 0 && c < COLS && alive[r * COLS + c]) {
        alive[r * COLS + c] = false;
        score += (ROWS - r) * 10;
        vy = -vy;
        if (--left == 0) {
          fill();
          serve();
        }
      }
      if (y > 660) {
        if (--lives == 0)
          over = true;
        else
          serve();
      }
    }
    void move(float to) { px = Math.max(PADDLE / 2, Math.min(360 - PADDLE / 2, to)); }

    @Override
    public boolean onTouchEvent(MotionEvent e) {
      if (e.getAction() == MotionEvent.ACTION_DOWN) {
        if (over || auto)
          reset();
        auto = false;
      }
      move(e.getX());
      return true;
    }
    @Override
    protected void onDraw(Canvas c) {
      c.drawColor(0xff101418);
      paint.setTextSize(16);
      paint.setTextAlign(Paint.Align.LEFT);
      paint.setColor(-1);
      c.drawText("" + score, 16, 34, paint);
      for (int i = 0; i < lives; i++) {
        paint.setColor(0xffff5a4f);
        c.drawCircle(338 - i * 22, 27, 7, paint);
      }
      for (int i = 0; i < alive.length; i++)
        if (alive[i]) {
          int l = i % COLS * BW, t = TOP + i / COLS * BH;
          paint.setColor(COLORS[i / COLS]);
          c.drawRoundRect(l + 2, t + 2, l + BW - 2, t + BH - 2, 5, 5, paint);
        }
      paint.setColor(-1);
      c.drawCircle(x, y, R, paint);
      paint.setColor(0xff3ddc84);
      c.drawRoundRect(px - PADDLE / 2, PY, px + PADDLE / 2, PY + 14, 7, 7, paint);
      paint.setTextAlign(Paint.Align.CENTER);
      if (auto) {
        paint.setColor(0xff9aa4ad);
        paint.setTextSize(16);
        c.drawText("tap to play", 180, 430, paint);
      }
      if (over) {
        paint.setColor(-1);
        paint.setTextSize(32);
        c.drawText("GAME OVER", 180, 400, paint);
        paint.setTextSize(16);
        c.drawText("tap to restart", 180, 436, paint);
      }
    }
  }
}
