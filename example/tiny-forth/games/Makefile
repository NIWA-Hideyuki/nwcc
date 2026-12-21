# tiny-forth game ports
#   make run    - play all three games in sequence
#   make rain / make star / make fire / make shoot - play one game
#   make check  - smoke test: no stderr, ANSI escapes present
TF := ../tiny-forth

.PHONY: all run rain star fire shoot check clean

all: run

run: rain star fire

rain:
	$(TF) digitalrain.4th

star:
	$(TF) starfield.4th

fire:
	$(TF) fireworks.4th

shoot:
	$(TF) shooter.4th

check:
	@for g in digitalrain starfield fireworks shooter; do \
	  echo "== $$g =="; \
	  timeout 5 $(TF) $$g.4th > /tmp/tf-$$g.out 2>/tmp/tf-$$g.err || true; \
	  test ! -s /tmp/tf-$$g.err || { cat /tmp/tf-$$g.err; exit 1; }; \
	  cat -v /tmp/tf-$$g.out | grep -q '\^\[\[' || { echo "no ANSI escapes"; exit 1; }; \
	  echo ok; \
	done

clean:
	rm -f /tmp/tf-digitalrain.out /tmp/tf-digitalrain.err \
	      /tmp/tf-starfield.out /tmp/tf-starfield.err \
	      /tmp/tf-fireworks.out /tmp/tf-fireworks.err \
	      /tmp/tf-shooter.out /tmp/tf-shooter.err
