bool keyboard_set_layout(keyboard_layout_t layout) {
    if (layout == KB_LAYOUT_IT) {
        current_layout = KB_LAYOUT_IT;
    } else if (layout < 0 || layout >= KB_LAYOUT_COUNT) {
        return false;  // Layout non valido
    }
    return true;
}
