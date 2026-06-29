#include <dirent.h>
#include <locale.h>
#include <ncurses.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/param.h>
#include <unistd.h>

typedef struct {
  char name[256];
  bool is_dir;
} Entry;

void render_list(WINDOW *win, Entry *entries, int *count, int *selected,
                 const char *path);
Entry *load_dir(const char *path, int *out_count);

void add_to_path(char *path, char *dir_name);

void remove_last_dir(char *path);

int main(int argc, char *argv[]) {
  char path[MAXPATHLEN];

  if ((argc >= 2 && strcmp(argv[1], ".") == 0) || argc == 1) {
    char *success = getcwd(path, sizeof(path));
    if (success == NULL) {
      perror("Could not get current dir!");
      return 1;
    }
  } else if (argc >= 2) {
    if (argv[1][0] == '.' && argv[1][1] == '/') {
      char cwd[MAXPATHLEN];
      if (getcwd(cwd, sizeof(cwd)) == NULL) {
        perror("getcwd() error");
        return 1;
      }

      snprintf(path, sizeof(path), "%s/%s", argv[1], cwd);
    } else {
      strncpy(path, argv[1], MAXPATHLEN - 1);
      path[MAXPATHLEN - 1] = '\0';
    }
  }

  setlocale(LC_ALL, "en_US.UTF-8");
  WINDOW *win = initscr();
  cbreak();
  noecho();
  noqiflush();
  keypad(win, TRUE);
  curs_set(0); // cursor invisible

  int selected = 0;

  while (TRUE) {
    int x, y;
    getmaxyx(win, y, x);
    werase(win);

    int count = 0;

    Entry *entries = load_dir(path, &count);

    if (entries == NULL) {
      free(entries);
      endwin();
      fprintf(stderr, "Could not open the given dir %s", path);
      return 1;
    }

    render_list(win, entries, &count, &selected, path);

    wrefresh(win);

    int key = wgetch(win);

    switch (key) {
    case KEY_DOWN:
    case 'j': {
      selected++;
      selected = MIN(selected, count - 1);
      break;
    }
    case KEY_UP:
    case 'k': {
      selected--;
      selected = MAX(selected, 0);
      break;
    }
    case '\n': {
      if (entries[selected].is_dir) {
        if (strcmp(entries[selected].name, "..") == 0) {
          remove_last_dir(path);
        } else {
          add_to_path(path, entries[selected].name);
        }

        selected = 0;
      }
      break;
    }
    case 'q': {
      free(entries);
      endwin();
      return 0;
    }
    }

    free(entries);

    usleep(5000);
  }

  endwin();

  return 0;
}

void render_list(WINDOW *win, Entry *entries, int *count, int *selected,
                 const char *path) {
  mvwaddstr(win, 0, 0, path);
  for (int i = 0; i < *count; i++) {
    Entry entry = entries[i];

    if (i == *selected) {
      wattron(win, A_REVERSE | A_BOLD);
    }

    char buf[264];
    snprintf(buf, sizeof(buf), "#%i: %s", i, entry.name);
    mvwaddstr(win, i + 1, 0, buf);

    if (i == *selected) {
      wattroff(win, A_REVERSE | A_BOLD);
    }
  }
}

Entry *load_dir(const char *path, int *out_count) {
  DIR *dir = opendir(path);

  if (dir == NULL) {
    fprintf(stderr, "Could not open the given dir %s", path);
    *out_count = 0;
    return NULL;
  }

  int cap = 128;
  int count = 0;
  Entry *entries = malloc(cap * sizeof(Entry));

  struct dirent *entry_raw;

  while ((entry_raw = readdir(dir)) != NULL) {
    if (strcmp(entry_raw->d_name, ".") == 0)
      continue;

    if (count >= cap) {
      cap *= 2;
      Entry *temp = realloc(entries, cap * sizeof(Entry));
      if (!temp) {
        perror("Faileed to realloc dynamically");
        free(entries);
        closedir(dir);
        *out_count = 0;
        return NULL;
      }
      entries = temp;
    }

    strncpy(entries[count].name, entry_raw->d_name,
            sizeof(entries[count].name) - 1);
    entries[count].name[sizeof(entries[count].name) - 1] = '\0';
    entries[count].is_dir = entry_raw->d_type == DT_DIR;
    count++;
  }

  *out_count = count;
  closedir(dir);
  return entries; /// free this shit
}

void add_to_path(char *path, char *dir_name) {
  char tmp[MAXPATHLEN];
  if (path[0] != '\0' && path[strlen(path) - 1] == '/') {
    snprintf(tmp, sizeof(tmp), "%s%s", path, dir_name);
  } else {
    snprintf(tmp, sizeof(tmp), "%s/%s", path, dir_name);
  }
  strncpy(path, tmp, MAXPATHLEN - 1);
  path[MAXPATHLEN - 1] = '\0';
}

void remove_last_dir(char *path) {
  int len = strlen(path);

  if (path[len - 1] == '/' && len > 1) {
    path[len - 1] = '\0';
    len--;
  }

  while (len > 1 && path[len - 1] != '/') {
    path[len - 1] = '\0';
    len--;
  }

  if (path[len - 1] == '/' && len > 1) {
    path[len - 1] = '\0';
    len--;
  }
}
