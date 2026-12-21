gcc -Wall -Wextra ultrabar2026.c -o ultrabar2026 \
  $(pkg-config --cflags --libs gtk+-3.0 gstreamer-1.0 gstreamer-pbutils-1.0) -lm -lcurl
./ultrabar2026