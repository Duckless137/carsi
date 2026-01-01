# CARSI
## C Adaptive Real-time Script Interface

Carsi is a lightweight library designed for easily creating interactive command sessions that are user-friendly and customizable.

# Building:
git clone https://github.com/Duckless137/carsi
make all
make install

# Contributing
Any contributions would be helpful. For small changes (ex. bug fixes), simply open a PR. For 
bigger changes or suggestions, please open an issue first.

## Todo:
- [ ] Fix major bugs
- [x] Add more comments to make code more readable and maintainable
- [ ] Add support for non-interactive commands
- [ ] Add images to readme
- [ ] Add better bounds checking and safety
- [ ] Add support for command history
- [ ] Add proper documentation
- [ ] Add Windows support (currently uses termios.h and makefile)
- [ ] Detach from C standard library if possible

Any help with these would be greatly appreciated, as I have a lot of work to do.

## Style guide:
Please follow these rules when contributing:

- Use 2 spaces instead of tabs.
- Declare variables in the traditional C-style at the top of scopes.
- Use fairly descriptive variable names.
- DO NOT use amigiously sized types (ints, longs, ect) in struct declarations. Only use c99's stdint types (uint32_t, etc). Pointers are exempt from this rule.
- Please don't suggest a Rust/C++ rewrite.
