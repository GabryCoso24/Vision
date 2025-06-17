#ifndef EDITOR_H
#define EDITOR_H

void editor_init(void);
void editor_open(const char* filename);
void editor_handle_input(char c);
void editor_save(void);
void editor_render(void);

#endif