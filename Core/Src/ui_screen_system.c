#include "ui_screen_system.h"

char* utf8rus(const char* source, char* target) // utf8 conversion for cyrillic letters
{
  uint16_t src_i, trg_i, k;
	
	if (!source || !target) return NULL;

  k = strlen(source); src_i = 0; trg_i = 0;

  unsigned char n;
  while (src_i < k) {
    n = source[src_i]; src_i++;

    if (n >= 0xC0) {
      switch (n) {
        case 0xD0: {
          n = source[src_i]; src_i++;
          if (n == 0x81) { n = 0xA8; break; }
          if (n >= 0x90 && n <= 0xBF) n = n + 0x30;
          break;
        }
        case 0xD1: {
          n = source[src_i]; src_i++;
          if (n == 0x91) { n = 0xB8; break; }
          if (n >= 0x80 && n <= 0x8F) n = n + 0x70;
          break;
        }
      }
    }
		target[trg_i++] = n;
  }
	target[trg_i] = '\0';
	
	return target;
}


void ui_clearScreen(UI_Screen* screen)
{
  for (uint8_t i = 0; i < screen->visuals_count; i++) {
      UI_Element_Visual *e = &screen->visuals[i];
			memset(e, 0, sizeof(*e));
  }
  for (uint8_t i = 0; i < screen->interactables_count; i++) {
      UI_Element_Interactable *e = &screen->interactables[i];
			memset(e, 0, sizeof(*e));
  }
	
	memset(screen, 0, sizeof(*screen));
	screen->general_callback = NULL; // No callback by default
}

UI_Element_Visual* ui_addVisualElement(UI_Screen *screen, UI_Element_Visual_Type type, uint8_t pos_x, uint8_t pos_y, uint8_t color, uint8_t tab_index, int8_t cursor_offset)
{
    if (screen->visuals_count >= UI_MAX_ELEMENT_COUNT)
        return NULL;

    UI_Element_Visual *e = &screen->visuals[screen->visuals_count++];
		memset(e, 0, sizeof(UI_Element_Visual));

		e->id = 0;
		e->offset_y_down = -1;
		e->offset_y_up = -1;
		
    e->type = type;
    e->pos_x = pos_x;
    e->pos_y = pos_y;
    e->color = color;
		e->alt_color = color;
    e->tab_index = tab_index;
		e->cursor_offset = cursor_offset;
    e->context = screen;

    return e;
}

UI_Element_Interactable* ui_bindInteractable(UI_Screen *screen, UI_Element_Visual *v, UI_Callback main_callback, UI_Callback selection_callback, UI_Callback onselect_callback)
{
	UI_Element_Interactable* inter = NULL;
	for (uint8_t i = 0; i < screen->interactables_count; i++)
	{
		if (screen->interactables[i].visual == v)
		{
			inter = &(screen->interactables[i]);
			break;
		}
	}
	
	if (inter == NULL)
	{
		if (screen->interactables_count >= UI_MAX_ELEMENT_COUNT)
      return NULL;
		
		inter = &(screen->interactables[screen->interactables_count++]);
	}

	memset(inter, 0, sizeof(UI_Element_Interactable));
	
	inter->id = 0;
	
  inter->visual = v;
	inter->main_callback = main_callback;
	inter->selection_callback = selection_callback;
	inter->onselect_callback = onselect_callback;
	inter->context = screen;
	
	return inter;
}

UI_Element_Visual* ui_addText(UI_Screen* screen, uint8_t x, uint8_t y, uint8_t color, uint8_t tab_index, int8_t cursor_offset, char* text, uint8_t font)
{
    UI_Element_Visual *e =
        ui_addVisualElement(screen, VISUAL_TYPE_TEXT, x, y, color, tab_index, cursor_offset);

    if (!e)
        return NULL;

		utf8rus(text, e->data.text.text);
    e->data.text.font = font;

    return e;
}

void ui_editText(UI_Element_Visual* e, char* new_text, uint8_t new_font)
{
	utf8rus(new_text, e->data.text.text);
	if (new_font)
	{
		e->data.text.font = new_font;
	}
}

UI_Element_Visual* ui_addBitmap(UI_Screen* screen, uint8_t x, uint8_t y, uint8_t color, uint8_t w, uint8_t h, uint8_t* bitmap)
{
    UI_Element_Visual* e =
        ui_addVisualElement(screen, VISUAL_TYPE_BITMAP, x, y, color, 0, -1);

    if (!e)
        return NULL;

    e->data.bitmap.w = w;
    e->data.bitmap.h = h;
		e->data.bitmap.data = bitmap;

    return e;
}

void ui_editBitmap(UI_Element_Visual* e, uint8_t new_w, uint8_t new_h, uint8_t* new_bitmap)
{
  e->data.bitmap.w = new_w;
  e->data.bitmap.h = new_h;
	e->data.bitmap.data = new_bitmap;
}


UI_Element_Visual* ui_findVisualById(UI_Screen* screen, uint8_t id)
{
	for (uint8_t i = 0; i < screen->visuals_count; i++)
	{
		if (screen->visuals[i].id == id)
		{
			return &(screen->visuals[i]);
		}
	}
	return NULL;
}

UI_Element_Interactable* ui_findInteractableByVisual(UI_Screen* screen, UI_Element_Visual* vis)
{
	for (uint8_t i = 0; i < screen->interactables_count; i++)
	{
		if (screen->interactables[i].visual == vis)
		{
			return &(screen->interactables[i]);
		}
	}
	return NULL;
}


void ui_setElementFlags(UI_Element_Visual* e, uint8_t flags, uint8_t add_or_remove)
{
	if (add_or_remove)
	{
		e->special_flags |= flags;
	}
	else
	{
		e->special_flags &= ~flags;
	}
}

uint8_t ui_checkElementFlags(UI_Element_Visual* e, uint8_t flags)
{
	return (e->special_flags & flags) != 0;
}


void ui_hoverNext(UI_Screen* screen, uint8_t direction)
{
	uint8_t tabindex_prev;
	if (screen->hovered == NULL)
	{
		tabindex_prev = direction ? 0 : 0xFF;
	}
	else
	{
		tabindex_prev = screen->hovered->tab_index;
	}
	
	uint8_t curr_diff = 0xFF;
	UI_Element_Visual *best = NULL;

	if (direction)  // forward
	{
		for (uint8_t i = 0; i < screen->visuals_count; i++)
		{
			uint8_t ti = screen->visuals[i].tab_index;
			if (ti == 0 || ui_checkElementFlags(&screen->visuals[i], UI_ELEMENT_FLAG_TAB_OFF))
				continue;

			if (ti > tabindex_prev)
			{
				uint8_t diff = (uint8_t)(ti - tabindex_prev);
				if (diff < curr_diff)
				{
					curr_diff = diff;
					best = &screen->visuals[i];
				}
			}
		}
	}
	else  // backward
	{
		for (uint8_t i = 0; i < screen->visuals_count; i++)
		{
			uint8_t ti = screen->visuals[i].tab_index;
			if (ti == 0 || ui_checkElementFlags(&screen->visuals[i], UI_ELEMENT_FLAG_TAB_OFF))
				continue;

			if (ti < tabindex_prev)
			{
				uint8_t diff = (uint8_t)(tabindex_prev - ti);
				if (diff < curr_diff)
				{
					curr_diff = diff;
					best = &screen->visuals[i];
				}
			}
		}
	}

	// If no candidate found (wrap)
	if (best == NULL)
	{
		// initialize best to first valid element
		for (uint8_t i = 0; i < screen->visuals_count; i++)
		{
			uint8_t ti = screen->visuals[i].tab_index;
			if (ti == 0 || ui_checkElementFlags(&screen->visuals[i], UI_ELEMENT_FLAG_TAB_OFF))
				continue;
			
			best = &screen->visuals[i];
			break;
		}

		if (best != NULL)
		{
			// now find min or max tab_index depending on direction
			for (uint8_t i = 0; i < screen->visuals_count; i++)
			{
				uint8_t ti = screen->visuals[i].tab_index;
				if (ti == 0 || ui_checkElementFlags(&screen->visuals[i], UI_ELEMENT_FLAG_TAB_OFF))
					continue;

				if (direction)
				{
					// backward? lowest tab_index
					if (ti < best->tab_index)
						best = &screen->visuals[i];
				}
				else
				{
					// forward? highest tab_index
					if (ti > best->tab_index)
						best = &screen->visuals[i];
				}
			}
		}
	}

	screen->hovered = best;
}

void ui_selectItem(UI_Screen* screen, uint8_t toggle, uint8_t is_selected)
{
	uint8_t old_selected = screen->item_is_selected;
	
	if (toggle)
	{
			screen->item_is_selected = !screen->item_is_selected;
	}
	else
	{
			screen->item_is_selected = is_selected;
	}
	
	if (old_selected != screen->item_is_selected && screen->hovered != NULL)
	{
		UI_Element_Interactable* i = ui_findInteractableByVisual(screen, screen->hovered);
		if (i != NULL && i->main_callback != NULL)
		{
			i->onselect_callback(screen, PRESS_TYPE_OK, i);
		}
	}
}


void UI_PerformUserInteraction(UI_Screen* screen, UI_Element_Press_Type interaction_type)
{
	switch (interaction_type)
	{
		case PRESS_TYPE_UP: case PRESS_TYPE_DOWN:
			if (screen->hovered != NULL && screen->item_is_selected)
			{
				if (!ui_checkElementFlags(screen->hovered, UI_ELEMENT_FLAG_TAB_OFF | UI_ELEMENT_FLAG_FUNC_OFF))
				{
					UI_Element_Interactable* i = ui_findInteractableByVisual(screen, screen->hovered);
					if (i != NULL && i->main_callback != NULL)
					{
						i->main_callback(screen, interaction_type, i);
					}
				}
				else
				{
					screen->item_is_selected = false;
				}
			}
			else
			{
				ui_hoverNext(screen, (interaction_type == PRESS_TYPE_UP)? 0 : 1);
			}
			break;
		case PRESS_TYPE_OK:
			if (screen->hovered != NULL && !ui_checkElementFlags(screen->hovered, UI_ELEMENT_FLAG_FUNC_OFF))
			{
				UI_Element_Interactable* i = ui_findInteractableByVisual(screen, screen->hovered);
				if (i != NULL)
				{
					if (i->selection_callback != NULL)
					{
						i->selection_callback(screen, interaction_type, i);
					}
					else if (i->main_callback != NULL)
					{
						i->main_callback(screen, interaction_type, i);
					}
				}
			}
			break;
		case PRESS_TYPE_OTHER:
		default:
			return;
	}
}


// Resources
uint8_t logo_ok_mark[LOGO_OK_MARK_SIZE] = {
	0x1C, 0x00,
  0x22, 0x00,
  0x41, 0x00,
  0xA0, 0x80,
  0xA0, 0x80,
  0x92, 0x80,
  0x94, 0x80,
  0x49, 0x00,
  0x22, 0x00,
  0x1C, 0x00
};

uint8_t logo_question_mark[LOGO_QUESTION_MARK_SIZE] = {
  0xFF, 0x80,
  0x80, 0x80,
  0x9C, 0x80,
  0xA2, 0x80,
  0x84, 0x80,
  0x88, 0x80,
  0x80, 0x80,
  0x88, 0x80,
  0x80, 0x80,
  0xFF, 0x80
};

uint8_t logo_error_alert[LOGO_ERROR_ALERT_SIZE] = {
	0x08, 0x00,
  0x14, 0x00,
  0x14, 0x00,
  0x2A, 0x00,
  0x2A, 0x00,
  0x49, 0x00,
  0x41, 0x00,
  0x88, 0x80,
  0x80, 0x80,
  0xFF, 0x80
};

uint8_t logo_seeder_state[LOGO_SEEDER_STATE_SIZE] = {
	0x1F,
  0x1F,
  0x1F,
  0x0F,
  0x06,
  0x68,
  0x90,
  0x90,
  0x60
};
