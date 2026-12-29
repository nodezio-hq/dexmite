package snake;
import android.app.Activity;
import android.content.Context;
import android.graphics.*;
import android.os.*;
import android.view.*;
import java.util.ArrayList;
import java.util.Random;

/** Tap left or right of the snake's head (or above/below) to turn. */
public class SnakeActivity extends Activity {
  @Override
  protected void onCreate(Bundle b) {
    super.onCreate(b);
    setContentView(new Game(this));
  }

  static class Game extends View implements Runnable {
    static final int CELL = 20, COLS = 18, ROWS = 29, TOP = 60;
    final Handler handler = new Handler(Looper.getMainLooper());
    final Random random = new Random();
    final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
    final ArrayList<int[]> snake = new ArrayList<int[]>();
    int dx, dy, fx, fy;
    boolean over;

    Game(Context c) {
      super(c);
      reset();
      handler.postDelayed(this, 150);
    }

    void reset() {
      snake.clear();
      for (int i = 0; i < 4; i++) snake.add(new int[] {6 - i, 14});
      dx = 1;
      dy = 0;
      over = false;
      food();
    }
    void food() {
      do {
        fx = random.nextInt(COLS);
        fy = random.nextInt(ROWS);
      } while (hits(fx, fy));
    }
    boolean hits(int x, int y) {
      for (int[] s : snake)
        if (s[0] == x && s[1] == y)
          return true;
      return false;
    }

    @Override
    public void run() {
      if (!over) {
        int x = snake.get(0)[0] + dx, y = snake.get(0)[1] + dy;
        if (x < 0 || y < 0 || x >= COLS || y >= ROWS || hits(x, y))
          over = true;
        else {
          snake.add(0, new int[] {x, y});
          if (x == fx && y == fy)
            food();
          else
            snake.remove(snake.size() - 1);
        }
        invalidate();
      }
      handler.postDelayed(this, 150);
    }
    @Override
    public boolean onTouchEvent(MotionEvent e) {
      if (e.getAction() != MotionEvent.ACTION_DOWN)
        return true;
      if (over) {
        reset();
        invalidate();
        return true;
      }
      float x = e.getX() - (snake.get(0)[0] + .5f) * CELL,
            y = e.getY() - TOP - (snake.get(0)[1] + .5f) * CELL;
      if (dx != 0) {
        dx = 0;
        dy = y < 0 ? -1 : 1;
      } else {
        dy = 0;
        dx = x < 0 ? -1 : 1;
      }
      return true;
    }
    @Override
    protected void onDraw(Canvas c) {
      c.drawColor(0xff101418);
      paint.setTextSize(24);
      paint.setTextAlign(Paint.Align.LEFT);
      paint.setColor(0xff3ddc84);
      c.drawText("Score " + (snake.size() - 4), 16, 40, paint);
      paint.setColor(0xff182028);
      c.drawRect(0, TOP, COLS * CELL, TOP + ROWS * CELL, paint);
      paint.setColor(0xffff5252);
      c.drawCircle(fx * CELL + 10, TOP + fy * CELL + 10, 8, paint);
      for (int i = 0; i < snake.size(); i++) {
        int[] s = snake.get(i);
        paint.setColor(i == 0 ? 0xffb9f6ca : 0xff3ddc84);
        c.drawRoundRect(
            s[0] * CELL + 1, TOP + s[1] * CELL + 1, s[0] * CELL + 19, TOP + s[1] * CELL + 19, 6, 6, paint);
      }
      if (over) {
        paint.setColor(-1);
        paint.setTextAlign(Paint.Align.CENTER);
        paint.setTextSize(32);
        c.drawText("GAME OVER", 180, 330, paint);
        paint.setTextSize(16);
        c.drawText("tap to restart", 180, 370, paint);
      }
    }
  }
}
