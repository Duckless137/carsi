#ifndef COMMANDSH_GUARD
#define COMMANDSH_GUARD
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <limits.h>

/* Maximum number of subcommands a
 * parent command can have.
 */
#define MAX_CHILDREN UINT32_MAX
/* Maximum length of a 
 * command name.
 */
#define MAX_NAME_LEN UINT16_MAX
/* Maximum depth of a command tree.
 */
#define MAX_DEPTH UINT8_MAX

/* Command flag. If this flag is set 
 * this command can have subcommands.
 */
#define CMDT_PNTCMD 0x01 
/* Command flag. If this flag is set 
 * this command will execute a function
 * if it is the end of a command.
 */
#define CMDT_ACTCMD 0x02
/* Command which is not named
 * and instead points to a variable
 * in which a pointer to a heap allocated
 * string will be placed. This string is 
 * NOT freed by the library and MUST be 
 * freed manually.
 */
#define CMDT_ARGCMD 0x04

/* In interactive mode, command and tab completions
 * are output to the terminal. Currently the only
 * flag. Might add more later.
 */
#define READ_INT 0x01
typedef void cmdact_t(void);

typedef struct command_s command_t;

/* Struct defenition for a list of commands.
 * No field here is requried to be 
 * touched by the user.
 */
typedef struct {
  command_t *cmd_list;
  uint32_t list_len;
} command_list_t;

/* Type for a command reader.
 * All members (excluding those
 * prefixed with '__') must be 
 * initialized manually. See
 * documentation for `create_command_list`.
 */
typedef struct {
  /* Pointer to the command list to use.
   */
  command_list_t *cmd_list;
  /* Buffer to store read lines in.
   * Cannot be bigger than 65535 bytes.
   */
  char *read_buf;
  /* File to read from. If `READ_INT` is set,
   * only use stdin here unless you REALLY know
   * what you're doing. NEVER have more than one
   * reader active on a single file.
   */
  FILE *input;
  /* Length of the buffer. Input will
   * stop after maximum length has been reached.
   */
  uint16_t buf_size;
  /* Flags:
   * - READ_INT: Interactive mode. Shows
   *   command completions in the terminal,
   *   and allows to the use of tab to complete
   *   commands.
   */
  uint8_t flags;
  /* Internal counter used by the reader.
   * Don't touch or you will face the wrath
   * of Gabriel, Judge of Hell (I'm serious).
   */
  uint8_t __max_arg_depth;
  /* Internal counter used by the reader.
   * Don't touch or you will face the wrath
   * of Zeus (I'm serious).
   */
  uint16_t __buf_i;
  /* Internal counter used by the reader.
   * Don't touch or you will face the 
   * wrath of Allah's Light (I'm serious).
   */
  uint16_t __buf_longest;
} cmdreader_t;

command_list_t create_command_list(uint32_t len);
void free_command_list(command_list_t *cmd_list);

/* Add a command to a command list.
 * Named commands must be added in alphabetical
 * order. Unnamed commands (commands with ARGCMD set)
 * must be added to the very end. If the ammount of 
 * arguments added is not exactly equal to the length
 * of the command list, a few things may happen:
 * 1. Instant fucking death
 * 2. Memory corruption
 * 3. Out of boundry error (segfault)
 * 4. Other misc. undefined behavior
 *
 * Arguments in order:
 * - If flag ARGCMD not set: name   (char *)
 * - If flag PNTCMD is  set: len    (uint32_t)
 * - If flag ACTCMD is  set: action (cmdact_t *)
 * - If flag ARGCMD is  set: arg    (char **)
 */
command_t *add_command(command_list_t *list, int flags, ...);

/* Add a subcommand to a parent command.
 * Named commands must be added in alphabetical
 * order. Unnamed commands (commands with ARGCMD set)
 * must be added to the very end. If the ammount of 
 * arguments added is not exactly equal to the `len`
 * field passed into the parent command's initalizer,
 * a few things may happen:
 * 1. George Bush releases a diss track against Richard Nixon
 * 2. Memory corruption
 * 3. Out of boundry error (segfault)
 * 4. Other misc. undefined behavior
 *
 * Arguments in order:
 * - If flag ARGCMD not set: name   (char *)
 * - If flag PNTCMD set:     len    (uint32_t)
 * - If flag ACTCMD set:     action (cmdact_t *)
 * - If flag ARGCMD set:     arg    (char **)
 */
command_t *add_subcommand(command_t *parent, int flags, ...);

/* Values for the reader must be set manually
 * before passing into `init_cmdreader`. Members
 * prefixed with `__` should be ignored.
 * Example:
 * ```
 * command_list_t list = create_command_list(0);
 * char buf[1024];
 *
 * cmdreader_t reader = {
 *   .cmd_list = list,
 *   .read_buf = buf,
 *   .input = stdin,
 *   .flags = READ_INT
 *   .buf_size = 1024
 * }
 *
 * init_cmdreader(&reader);
 * // Do stuff...
 * free_cmdreader(&reader);
 * ```
 */
int init_cmdreader(cmdreader_t *reader);

/* Reads from input, parses, and executes commands.
 */
int cmd_read(cmdreader_t *reader);
/* Frees the reader. This DOES NOT 
 * free the command list associated with the reader.
 * Actually this function doesn't do shit unless
 * the flag READ_INT is set. Call it anyway, because
 * I might make it do something later.
 */
int free_cmdreader(cmdreader_t *reader);

/* Method for debugging command lists.
 * Prints out a tree view of a command
 * list and its children.
 */
void debug_command_list(const command_list_t *cmd_list);

/* Method for debugging commands.
 * Prints out a tree view of a command
 * and its children, if any.
 */
void debug_command(const command_t *cmd);

#endif // !COMMANDSH_GUARD
