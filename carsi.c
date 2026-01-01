#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>
#include <termios.h>
#include "carsi.h"

/* Struct defenition for a command.
 * No field here is requried to be 
 * touched by the user.
 */
struct command_s {
  /* DO NOT REORDER */
  command_t *subcmd_list;
  /* DO NOT REORDER */
  uint32_t list_len;
  /* Could be removed if needed, but would
   * require refactoring. Keeping for now.
   */
  uint8_t flags;
  uint8_t depth;
  uint16_t name_len;
  char *name;
  cmdact_t *action;
  char **arg;
};

typedef struct {
  char **arg_ptr;
  uint16_t offset;
  uint16_t len;
} argcomplete_t;

#define print_indents(I) \
  do { \
    size_t __i;\
    for (__i = 0; __i < I; __i++) printf("│  ");\
  } while (0);\

static void print_command(const command_t *cmd, const uint32_t indent) {
  command_t *subcmd, *list;
  uint32_t i, len, flags;
  size_t __i;
  len = cmd->list_len;
  list = cmd->subcmd_list;
  flags = cmd->flags;
  print_indents(indent);
  printf("├─ Arg: %p\n", cmd->arg);
  print_indents(indent);
  printf("├─ Name: %s\n", cmd->name);
  print_indents(indent);
  printf("├─ Name len: %hu\n", cmd->name_len);
  print_indents(indent);
  printf("├─ Flags:");
  if (flags & CMDT_PNTCMD) printf(" PNT");
  if (flags & CMDT_ARGCMD) printf(" ARG");
  if (flags & CMDT_ACTCMD) printf(" ACT");
  if (!flags) printf(" N/A");
  putchar('\n');
  print_indents(indent);
  printf("├─ Len: %u\n", len);
  print_indents(indent);
  printf("├─ List: %p\n", list);
  if (! list) return;
  for (i = 0; i < len; i++) {
    print_indents(indent + 1);
    printf("├─ %u.\n", i + 1);
    subcmd = list + i;
    print_command(subcmd, indent + 2);
  }
}

void debug_command(const command_t *cmd) {
  printf("Command:\n");
  print_command(cmd, 0);
}

void debug_command_list(const command_list_t *cmd_list) {
  command_t *cmd, *list;
  uint32_t i, j, len;
  len = cmd_list->list_len;
  list = cmd_list->cmd_list;

  printf("Command list:\n");
  printf("├─ Len: %u\n", len);
  printf("├─ List: %p\n", list);
  for (i = 0; i < len; i++) {
    print_indents(1);
    printf("├─ %u.\n", i + 1);
    cmd = list + i;
    print_command(cmd, 2);
  }
}

static uint32_t get_argcmd_depth(const command_t *list, const uint32_t len, uint32_t depth) {
  uint32_t new_depth, i, flags;
  const command_t *cmd;
  for (i = 0; i < len; i++) {
    new_depth = depth;
    cmd = list + i; 
    flags = cmd->flags;
    if (flags & CMDT_ARGCMD) new_depth++;
    if (flags & CMDT_PNTCMD)
      new_depth = get_argcmd_depth(cmd->subcmd_list, cmd->list_len, new_depth);

    if (new_depth > depth) depth = new_depth;
  }
  return depth;
}

#define cmd_assert(statement, msg) \
if (! (statement)) { \
  fprintf(stderr, "ASSERTION FAILED: " msg "\n"); \
  exit(127); \
}

#define check_flg(val, flg) (val & flg)

static bool is_greater(char *str1, char *str2) {
  size_t i;
  for (i = 0; str1[i]; i++) {
    if (!str2[i]) return true;
    if (str1[i] < str2[i])
      return false;
    else if (str1[i] > str2[i])
      return true;
  }
  return false;
}

static void create_cmd_from_flags(command_t *buf, uint32_t cap, int flags, va_list ap) {
  char *name, *name_2;
  uint32_t len;

  buf->flags = flags;
  if (!(flags & CMDT_ARGCMD)) {
    name = va_arg(ap,char*); 
    buf->name = name;
    buf->name_len = strlen(name);
  } else {
    name = NULL;
    buf->name = NULL;
    buf->name_len = 0;
  }


  if (flags & CMDT_PNTCMD) {
    len = va_arg(ap, uint32_t);
    buf->subcmd_list = malloc(sizeof(command_t) * len);
  } else
    buf->subcmd_list = NULL;
  buf->list_len = 0;

  if (flags & CMDT_ACTCMD)
     buf->action = va_arg(ap, cmdact_t *); 
  else
     buf->action = NULL;

  if (flags & CMDT_ARGCMD)
     buf->arg = va_arg(ap, char **); 
  else
     buf->arg = NULL;

  if (cap > 0) {
    name_2 = (buf - 1)->name;
    if (name_2 == NULL) {
      cmd_assert(name, "ARGCMD commands must be last");
      cmd_assert(!name, "Cannot have more than one ARGCMD");
    }

    cmd_assert(is_greater(name, name_2), "Commands MUST be in alphabetical order");
  }
}


command_t *add_subcommand(command_t *parent, int flags, ...) {
  uint32_t len, depth;
  command_t *buf;
  cmd_assert(parent->flags & CMDT_PNTCMD, "Parent must have parent flag!");

  len = parent->list_len++;
  buf = parent->subcmd_list + len;
  depth = parent->depth + 1;
  cmd_assert(depth <= MAX_DEPTH, "Command tree cannot be deeper than 255 children!");
  va_list ap;
  va_start(ap, flags);
  create_cmd_from_flags(buf, len, flags, ap);
  va_end(ap);

  return buf;
}

command_t *add_command(command_list_t *list, int flags, ...) {
  uint32_t len;
  command_t *buf; 
  cmd_assert(!(flags & CMDT_ARGCMD), "Cannot have arg command in the tree root!");
  
  len = list->list_len++;
  buf = list->cmd_list + len;

  va_list ap;
  va_start(ap, flags);
  create_cmd_from_flags(buf, len, flags, ap);
  va_end(ap);

  buf->depth = 0;

  return buf;
}

command_list_t create_command_list(uint32_t len) {
  command_list_t list = {
    .cmd_list = malloc(sizeof(command_t) * len),
    .list_len = 0
  };
  return list;
}
static void free_command(command_t*cmd) {
  size_t i;
  command_t *list = cmd->subcmd_list;
  uint32_t len = cmd->list_len;
  if (list == NULL) return;

  for (i = 0; i < len; i++)
    free_command(list + i);

  free(list);
}

void free_command_list(command_list_t *cmd_list) {
  size_t i;
  command_t *list = cmd_list->cmd_list;
  cmd_list->cmd_list = NULL;

  uint32_t len = cmd_list->list_len;
  if (list == NULL) return;

  for (i = 0; i < len; i++)
    free_command(list + i);

  free(list); 
}

int init_cmdreader(cmdreader_t *reader) {
  static struct termios finfo;
  command_list_t list = *reader->cmd_list;
  int fd;
  int err;
  reader->__buf_i = 0;
  reader->__max_arg_depth = get_argcmd_depth(list.cmd_list, list.list_len, 0);
  memset(reader->read_buf, ' ', reader->buf_size);
  if (reader->flags & READ_INT) {
    fd = fileno(reader->input);
    fputs("\033[?25l", stdout);
    err = tcgetattr(fd, &finfo);
    if (err) {
      perror("Could not set term attributes");
      return 1;
    }
    finfo.c_lflag &= ~ICANON;
    finfo.c_lflag &= ~(ECHO | ECHOE | ECHOK | ECHONL);
    finfo.c_cc[VMIN] = 0;
    finfo.c_cc[VTIME] = 0;
    err = tcsetattr(fd, TCSANOW, &finfo);
    if (err) {
      perror("Could not set term attributes");
      return 1;
    }
  }
  return 0;
}
int free_cmdreader(cmdreader_t *reader) {
  static struct termios finfo;
  int fd;
  int err;
  if (reader->flags & READ_INT) {
    fd = fileno(reader->input);
    fputs("\033[?25h", stdout);
    err = tcgetattr(fd, &finfo);
    if (err) {
      perror("Could not get term attributes");
      return 1;
    }
    finfo.c_lflag |= ICANON;
    finfo.c_lflag |= (ECHO | ECHOE | ECHOK | ECHONL);
    finfo.c_cc[VMIN] = 0;
    finfo.c_cc[VTIME] = 0;
    err = tcsetattr(fd, TCSANOW, &finfo);
    if (err) {
      perror("Could not set term attributes");
      return 1;
    }
  }
  return 0;
}

static int get_next_word(const char *buf, uint32_t len, uint32_t *start_ptr,char termc) {
  uint32_t start = *start_ptr;
  char ch = buf[start];
  
  while (start < len) {
    ch = buf[start++]; 
    if (ch == termc) break;
    switch (ch) {
      case '\'':
        get_next_word(buf, len, &start, '\'');
        break;
      case '"':
        get_next_word(buf, len, &start, '\"');
        break;
      case '\\':
        start++;
        break;
      default:
        break;
    }
  } 

  *start_ptr = start;
  return 0;
}

typedef struct {
  uint16_t start, end;
} slice_t;

static slice_t parse_one_arg(cmdreader_t *reader, uint32_t *start) {
  uint32_t slice_start, slice_end;
  slice_t slice;
  slice_start = *start;
  get_next_word(reader->read_buf, reader->__buf_i, start, ' ');
  slice_end = *start;

  slice.start = slice_start;
  slice.end = slice_end;

  return slice;
}

typedef struct {
  uint32_t idx;
  uint32_t matching_letters;
} foundcmd_t;

static foundcmd_t find_command(const char *name, uint32_t name_len, const command_t *list, uint32_t list_len) {
  size_t word_i, letter_i, count, max, len_check, list_lower;
  char ch, cmp_ch, *cmp_name;
  uint32_t argcmd_idx;
  int has_argcmd;
  foundcmd_t res;
  count = 0;
  max = 0;
  list_lower = 0;
  res.idx = 0;
  res.matching_letters = 0;
  has_argcmd = 0;

  if (list[list_len - 1].flags & CMDT_ARGCMD) {
    has_argcmd = 1;
    argcmd_idx = --list_len;
  }
  len_check = list_len;

  while (len_check) {
   len_check >>= 1; 
   max++;
  }
  
  word_i = (list_len--) >> 1;

  while (count < max) {
    count++;
    cmp_name = list[word_i].name;
    
    for (letter_i = 0; letter_i < name_len; letter_i++) {
      ch = name[letter_i];
      cmp_ch = cmp_name[letter_i];
      if (cmp_ch == '\0') {
         if (letter_i == name_len) {
          res.idx = word_i;
          res.matching_letters = letter_i;
          return res;
         } else {
          letter_i = 0;
          break;
         }
      }

      if (ch < cmp_ch) {
        list_len = word_i;
        word_i = (list_len + list_lower) >> 1;
        letter_i = 0;
        break;
      } else if (ch > cmp_ch) {
        list_lower = word_i;
        word_i = (list_len + list_lower) >> 1;
        letter_i = 0;
        break;
      }
    }

    if (
      letter_i > res.matching_letters || 
      (letter_i == res.matching_letters && res.idx > word_i)) 
    {
      res.idx = word_i;
      res.matching_letters = letter_i;
    }
  }
  if (has_argcmd && res.matching_letters == 0) {
    res.idx = argcmd_idx; 
  }

  return res;
}

static void handle_interactive(cmdreader_t *reader);
int cmd_read(cmdreader_t *reader) {
  if (reader->flags & READ_INT)
    handle_interactive(reader);

  return 0;
}

static void handle_interactive(cmdreader_t *reader) {
  int ch, tab;
  int try_exec;
  uint32_t buf_max;
  uint32_t buf_i;
  uint32_t len, body_len, i, start;
  uint32_t argcomplete_i;
  size_t bytes_read, bytes_written;
  char *buf, *str_buf;
  FILE *input;
  slice_t slice;
  foundcmd_t found_cmd_meta;
  command_t *found_cmd;
  command_list_t list;
  argcomplete_t argcomplete_list[reader->__max_arg_depth];
  argcomplete_t *argcomplete_ptr, argcomplete;

  tab = 0;
  try_exec = 0;
  argcomplete_i = 0;
  start = 0;
  bytes_read = 0;
  bytes_written = 0;
  buf_i   = reader->__buf_i;
  buf_max = reader->buf_size;
  buf     = reader->read_buf;
  input   = reader->input;
  list    = *reader->cmd_list;
  found_cmd = NULL;


  /* Read file until cannot find any more user input,
   * then adds found data to buffer.
   */
  do {
    ch = getc(input);
    switch (ch) {
      case -1:
        break;
      case 0x8:
        while (buf[--buf_i] != ' ') {
          buf[buf_i] = ' ';
          if (buf_i <= 0) break;
        }
        bytes_read++;
        break;
      case '\t':
        tab = 1;
        bytes_read++;
        break;
      case '\n':
        try_exec = 1;
        bytes_read++;
        break;
      case 0x7F:
        if (buf_i > 0) {
          buf[--buf_i] = ' ';
          bytes_read++;
        }
        break;
      default:
        if (' ' <= ch && ch <= '~') {
          if (buf_i < buf_max) {
            buf[buf_i++] = ch; 
            bytes_read++;
          }
        } else {
          printf("%x", ch);
        }
    }
  } while (ch != -1);
  clearerr(reader->input);
  if (bytes_read == 0) return;
  reader->__buf_i = buf_i;
  /* Go back to beginning of line */
  putc('\r', stdout);
  /* Recurse through all input args */
  while (start < buf_i) {
    slice = parse_one_arg(reader, &start);
    len = slice.end - slice.start;
    /* `len` includes the arg lenth plus whitespace
     * if any, so trimmed length is stored in `body_len`
     */
    body_len = len - (buf[slice.end - 1] == ' ');

    /* Look for valid command */
    if (list.cmd_list) {
      found_cmd_meta = find_command(buf + slice.start, body_len, list.cmd_list, list.list_len);
      found_cmd = list.cmd_list + found_cmd_meta.idx;
    } else {
      /* If no command found, set matching_letters to 0 */
      found_cmd_meta.matching_letters = 0;      
      found_cmd = NULL;
    }

    if (found_cmd_meta.matching_letters > 0) {
      if (found_cmd_meta.matching_letters == found_cmd->name_len) {
        /* If full command is typed out just print */
        bytes_written += fwrite(buf + slice.start, 1, len, stdout);
        list = *((command_list_t *) found_cmd);
      } else if (body_len != len) {
        /* If user tried to go to next arg
         * at end of incomplete command
         */
        list.cmd_list = NULL;
        list.list_len = 0;
        try_exec = 0;
        fputs("\x1b[31m", stdout);
        bytes_written += fwrite(buf + slice.start, 1, len, stdout);
        fputs("\x1b[0m", stdout);
      } else if (slice.end == buf_i) {
        /* If user types incomplete
         * command at the end of command 
         * string
         */
        if (tab) {
          /* If user tried to autocomplete
           * then copy rest of command to 
           * buffer
           */
          memcpy(
            buf + slice.start + found_cmd_meta.matching_letters, 
            found_cmd->name + found_cmd_meta.matching_letters, 
            found_cmd->name_len - found_cmd_meta.matching_letters
          ); 
          bytes_written += fwrite(buf + slice.start, 1, found_cmd->name_len, stdout);
          reader->__buf_i = buf_i += found_cmd->name_len - found_cmd_meta.matching_letters;
        } else {
          /* Print remaining part of command in 
           * dark grey letters
           */
          bytes_written += fwrite(buf + slice.start, 1, len, stdout);
          fputs("\x1b[30m", stdout);
          bytes_written += fwrite(
            found_cmd->name + found_cmd_meta.matching_letters, 
            1, found_cmd->name_len - found_cmd_meta.matching_letters, 
            stdout
          );
          fputs("\x1b[0m", stdout);
        }
        
        /* User cannot execute if last command is not ACTCMD */
        if (!(found_cmd->flags & CMDT_ACTCMD)) try_exec = 0;
        break;
      } else {
        /* If command is incomplete and not last command
         * print in red to alert user
         */
        if (found_cmd_meta.matching_letters < found_cmd->name_len) {
          fputs("\x1b[31m", stdout);
          try_exec = 0;
        }
        bytes_written += fwrite(buf + slice.start, 1, len, stdout);
        fputs("\x1b[0m", stdout);
      }
    } else if (found_cmd && found_cmd->flags & CMDT_ARGCMD) {
      /* Ignore lack of matching letters
       * if argcmd was found
       */
      if (try_exec) {
        argcomplete_ptr = argcomplete_list + argcomplete_i++;
        argcomplete_ptr->offset = slice.start; 
        argcomplete_ptr->len = body_len; 
        argcomplete_ptr->arg_ptr = found_cmd->arg; 
      }
      bytes_written += fwrite(buf + slice.start, 1, len, stdout);
      list = *((command_list_t*) found_cmd);
    } else {
      /* If command list has no arg commands and no 
       * matches, print user text in red and unset `try_exec`
       */
      list.cmd_list = NULL;
      list.list_len = 0;
      try_exec = 0;
      fputs("\x1b[31m", stdout);
      bytes_written += fwrite(buf + slice.start, 1, len, stdout);
      fputs("\x1b[0m", stdout);
    }
  }
  /* Print dummy cursor */
  fputs("\x1b[7m \x1b[0m", stdout);
  bytes_written++;

  if (bytes_written < reader->__buf_longest)
    fwrite(buf + start, 1, reader->__buf_longest - bytes_written, stdout); 
  reader->__buf_longest = bytes_written;
  /* Only execute command if return was pressed
   * and commands are all valid
   */
  if (try_exec) {
    for (i = 0; i < argcomplete_i; i++) {
      argcomplete = argcomplete_list[i];
      str_buf = malloc(argcomplete.len + 1);
      strncat(str_buf, buf + argcomplete.offset, argcomplete.len);
      *argcomplete.arg_ptr = str_buf;
    }

    putchar('\n');
    /* Reset buffer */
    memset(buf, ' ', buf_i);
    reader->__buf_i = 0;
    reader->__buf_longest = 0;
    found_cmd->action();
  }
  return;
}
