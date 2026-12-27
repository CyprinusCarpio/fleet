#include <FLE/Fle_Listview.hpp>

#include <FL/Fl_Window.H>
#include <FL/fl_draw.H>
#include <FL/Fl_Tooltip.H>

#include <algorithm>

inline bool intersect(int ax1, int ay1, int ax2, int ay2, int bx1, int by1, int bx2, int by2)
{
	if (ax1 > ax2) std::swap(ax1, ax2);
	if (ay1 > ay2) std::swap(ay1, ay2);

	if (bx1 > bx2) std::swap(bx1, bx2);
	if (by1 > by2) std::swap(by1, by2);

	if (ax2 < bx1 || ax1 >= bx2 || ay2 < by1 || ay1 >= by2)
	{
		return false;
	}

	return true;
}

inline bool intersect_x(int ax1, int ax2, int bx1, int bx2)
{
	return intersect(ax1, 0, ax2, 1, bx1, 0, bx2, 1);
}

inline bool intersect_y(int ay1, int ay2, int by1, int by2)
{
	return intersect(0, ay1, 1, ay2, 0, by1, 1, by2);
}

void Fle_Listview::scr_callback(Fl_Widget* w, void* data)
{
	Fle_Listview* lv = (Fle_Listview*)w->parent();
	bool horizontal = data == (void*)1;
	
	// Update only if currently scrolled past max
	if (horizontal)
	{
		int maxScroll = std::max(0, lv->m_itemsBBoxX + (2 * lv->m_margin) - lv->w());
		if (lv->m_hscrollbar.value() > maxScroll)
			lv->update_scrollbars();
	}
	else
	{
		int maxScroll = std::max(0, lv->m_itemsBBoxY + (2 * lv->m_margin) - lv->h());
		if (lv->m_vscrollbar.value() > maxScroll)
			lv->update_scrollbars();
	}


	lv->listview_redraw();
}

Fle_Listview::Fle_Listview(int X, int Y, int W, int H, const char* l) : Fl_Group(X, Y, W, H, l),
m_hscrollbar(0, 0, 0, 0, 0), m_vscrollbar(0, 0, 0, 0, 0)
{
	m_displayMode = FLE_LISTVIEW_DISPLAY_DETAILS;
	m_state = FLE_LISTVIEW_DETAILS_HIGHLIGHT | FLE_LISTVIEW_REDRAW | FLE_LISTVIEW_DND;
	m_headersHeight = 20;
	m_focusedItem = -1;
	m_lastSelectedItem = -1;
	m_itemsBBoxX = 0;
	m_itemsBBoxY = 0;
	m_sortedByProperty = -2;
	m_margin = 5;
	m_clickedOnPropertyHeader = -1;
	m_headersColor = FL_BACKGROUND_COLOR;
	m_callbackItem = nullptr;
	m_columnWidth = 0;
	m_dragX = 0;
	m_dragY = 0;
	m_resizingHeaderProperty = -2;
	m_lastGridX = -1;
	m_lastGridY = -1;
	m_itemDrag = false;
	m_lastAtItem = nullptr;
	m_hscrollbar.type(FL_HORIZONTAL);
	m_hscrollbar.when(FL_WHEN_CHANGED);
	m_vscrollbar.when(FL_WHEN_CHANGED);
	m_hscrollbar.callback(scr_callback, (void*)1);
	m_vscrollbar.callback(scr_callback, (void*)0);
	set_property_order({});
	set_property_widths({});
	set_display_mode(FLE_LISTVIEW_DISPLAY_DETAILS);

	end();
	when(FL_WHEN_CHANGED);

	box(FL_DOWN_BOX);
	color(FL_BACKGROUND2_COLOR);
}

Fle_Listview::~Fle_Listview()
{
}

void Fle_Listview::arrange_items()
{
	if (w() == 0 || h() == 0) return;

	Fle_Listview_Display_Mode mode = get_display_mode();

	int X = 0;
	int Y = (mode == FLE_LISTVIEW_DISPLAY_DETAILS ? m_headersHeight : 0);
	int W = 0;
	int H = 0;

	recalc_item_column_width();
	int widest = m_columnWidth;
	int columnSum = 0;

	m_itemsBBoxX = 0;
	m_itemsBBoxY = 0;

	for (int i = 0; i < m_items.size(); i++)
	{
		Fle_Listview_Item* item = m_items[i];

		switch (mode)
		{
		case FLE_LISTVIEW_DISPLAY_ICONS:
			W = 76;
			H = 76;
			if (X > 0 && X + W > w() - Fl::scrollbar_size() - (2 * m_margin))
			{
				X = 0;
				Y += 76;
			}
			break;
		case FLE_LISTVIEW_DISPLAY_SMALL_ICONS:
			H = 20;
			W = widest;
			if (X > 0 && X + W > w() - Fl::scrollbar_size() - (2 * m_margin))
			{
				X = 0;
				Y += 20;
			}
			break;
		case FLE_LISTVIEW_DISPLAY_DETAILS:
			H = 20;
			W = w() - (2 * m_margin);

			// At this point in time the scrollbar may or may not be visible
			// need to check if it WILL be visible
			if (m_items.size() * 20 > h() - m_headersHeight) W -= Fl::scrollbar_size();
			break;
		case FLE_LISTVIEW_DISPLAY_LIST:
			W = widest;
			H = 20;
			if (Y > 0 && Y + H > h() - Fl::scrollbar_size() - (2 * m_margin))
			{
				X += widest;
				Y -= columnSum;
				columnSum = 0;
			}
			columnSum += H;
			break;
		case FLE_LISTVIEW_DISPLAY_TOOLBOX:
			W = 32;
			H = 32;
			if (X > 0 && X + W > w() - Fl::scrollbar_size() - (2 * m_margin))
			{
				X = 0;
				Y += 32;
			}
			break;
		}

		item->resize(X, Y, W, H);

		if (X + W > m_itemsBBoxX) m_itemsBBoxX = X + W;
		if (Y + H > m_itemsBBoxY) m_itemsBBoxY = Y + H;

		switch (mode)
		{
		case FLE_LISTVIEW_DISPLAY_ICONS:
			X += 76;
			break;
		case FLE_LISTVIEW_DISPLAY_SMALL_ICONS:
			X += widest;
			break;
		case FLE_LISTVIEW_DISPLAY_DETAILS:
		case FLE_LISTVIEW_DISPLAY_LIST:
			Y += 20;
			break;
		case FLE_LISTVIEW_DISPLAY_TOOLBOX:
			X += 32;
			break;
		}
	}

	m_state &= ~FLE_LISTVIEW_NEEDS_ARRANGING;

	update_scrollbars();

	listview_redraw();
}

void Fle_Listview::keyboard_select(int key)
{	
	if (m_items.empty()) return;

	if (m_focusedItem == -1)
	{
		set_focused(0);
		return;
	}

	if (m_focusedItem < 0 || m_focusedItem >= (int)m_items.size()) return;

	int itemToFocus = -1;
	int itemWidth = m_items[m_focusedItem]->w();

	switch (get_display_mode())
	{
	case FLE_LISTVIEW_DISPLAY_LIST:
		if (key == FL_Right)
			itemToFocus = m_focusedItem + std::max(1, (int)((h() - (2 * m_margin) - Fl::scrollbar_size()) / 20));
		if (key == FL_Left)
			itemToFocus = m_focusedItem - std::max(1, (int)((h() - (2 * m_margin) - Fl::scrollbar_size()) / 20));
	case FLE_LISTVIEW_DISPLAY_DETAILS:
		if (key == FL_Down)
			itemToFocus = m_focusedItem + 1;
		if (key == FL_Up)
			itemToFocus = m_focusedItem - 1;
		break;
	case FLE_LISTVIEW_DISPLAY_TOOLBOX:
	case FLE_LISTVIEW_DISPLAY_ICONS:
	case FLE_LISTVIEW_DISPLAY_SMALL_ICONS:
		if (itemWidth <= 0) return;
		if (key == FL_Right)
			itemToFocus = m_focusedItem + 1;
		if (key == FL_Left)
			itemToFocus = m_focusedItem - 1;
		if (key == FL_Down)
			itemToFocus = m_focusedItem + std::max(1, (int)((w() - (2 * m_margin) - Fl::scrollbar_size()) / itemWidth));
		if (key == FL_Up)
			itemToFocus = m_focusedItem - std::max(1, (int)((w() - (2 * m_margin) - Fl::scrollbar_size()) / itemWidth));
		break;
	}

	if (itemToFocus < 0) return;
	if (itemToFocus > (int)m_items.size() - 1) return;

	set_focused(itemToFocus);
}

void Fle_Listview::get_grid_xy_at(int X, int Y, int& gridX, int& gridY)
{
	gridX = 0;
	gridY = 0;
	
	int scrX = m_hscrollbar.value();
	int scrY = m_vscrollbar.value();

	Fle_Listview_Display_Mode mode = get_display_mode();

	if (mode == FLE_LISTVIEW_DISPLAY_DETAILS)
	{
		gridY = (Y - y() - m_margin - m_headersHeight + scrY) / 20;
	}
	else if (mode == FLE_LISTVIEW_DISPLAY_ICONS)
	{
		gridX = (X - x() - m_margin + scrX) / 76;
		gridY = (Y - y() - m_margin + scrY) / 76;
	}
	else if (mode == FLE_LISTVIEW_DISPLAY_TOOLBOX)
	{
		gridX = (X - x() - m_margin + scrX) / 32;
		gridY = (Y - y() - m_margin + scrY) / 32;
	}
	else
	{
		int columnWidth = get_item_column_width();
		if (columnWidth <= 0 && !m_items.empty())
			columnWidth = get_item(0)->w();
		if (columnWidth <= 0)
			columnWidth = 1;
		gridX = (X - x() - m_margin + scrX) / columnWidth;
		gridY = (Y - y() - m_margin + scrY) / 20;
	}
}

void Fle_Listview::drag_select(int x1, int y1, int x2, int y2)
{
	bool ctrl = Fl::event_ctrl();
	std::vector<int> dragged;

	for (int i = 0; i < (int)m_items.size(); i++)
	{
		Fle_Listview_Item* item = get_item(i);

		if(intersect(x1, y1, x2, y2, item->x(), item->y(), item->x() + item->w(), item->y() + item->h()))
		{
			dragged.push_back(i);

			if (!item->is_selected())
			{
				item->set_selected(true);
				if (when() & FL_WHEN_CHANGED)
					do_callback_for_item(item, FLE_LISTVIEW_REASON_SELECTED);
			}
		}
		else if (item->is_selected() && !ctrl)
		{
			item->set_selected(false);
			if (when() & FL_WHEN_CHANGED)
				do_callback_for_item(item, FLE_LISTVIEW_REASON_DESELECTED);
		}
	}

	if (ctrl)
	{
		for (int index : dragged)
		{
			if (std::find(m_selected.begin(), m_selected.end(), index) == m_selected.end())
				m_selected.push_back(index);
		}
		std::sort(m_selected.begin(), m_selected.end());
	}
	else
	{
		m_selected = dragged;
	}
}

void Fle_Listview::update_scrollbars()
{
	const int scrollSize = Fl::scrollbar_size();
	auto setScroll = [](Fl_Scrollbar& sb, int pos, int window, int total)
	{
		if (window < 1) window = 1;
		if (total < window) total = window;
		int maxPos = total - window;
		if (pos < 0) pos = 0;
		if (pos > maxPos) pos = maxPos;
		sb.value(pos, window, 0, total);
	};

	if (get_display_mode() == FLE_LISTVIEW_DISPLAY_LIST)
	{
		m_vscrollbar.hide();
		m_vscrollbar.value(0);

		int totalWidth = m_itemsBBoxX + (2 * m_margin);
		if (totalWidth > w())
		{
			m_hscrollbar.show();
			m_hscrollbar.resize(x() + Fl::box_dx(box()), y() + h() - scrollSize - Fl::box_dy(box()), w() - Fl::box_dw(box()), scrollSize);
			setScroll(m_hscrollbar, (int)m_hscrollbar.value(), w(), totalWidth);
		}
		else
		{
			m_hscrollbar.hide();
			m_hscrollbar.value(0);
		}
	}
	else if (get_display_mode() == FLE_LISTVIEW_DISPLAY_DETAILS)
	{
		int propertiesWidthSum = 0;
		const std::vector<int>& propertyWidths = get_property_order();

		for(int i : propertyWidths)
		{
			propertiesWidthSum += get_property_header_width(i);
		}

		int contentWidth = propertiesWidthSum + m_margin;
		int contentHeight = m_items.empty() ? 0 : (m_itemsBBoxY - m_headersHeight) + (2 * m_margin);
		if (contentHeight < 0) contentHeight = 0;

		bool hscrollbarVisible = false;
		bool vscrollbarVisible = false;
		for (int pass = 0; pass < 3; pass++)
		{
			int availableWidth = w() - (vscrollbarVisible ? scrollSize : 0);
			bool newH = contentWidth > availableWidth;
			int availableHeight = h() - m_headersHeight - (newH ? scrollSize : 0);
			bool newV = contentHeight > availableHeight;

			hscrollbarVisible = newH;
			vscrollbarVisible = newV;
		}

		if (hscrollbarVisible)
		{
			m_hscrollbar.show();
			m_hscrollbar.resize(x() + Fl::box_dx(box()),
				y() + h() - scrollSize - Fl::box_dy(box()),
				w() - Fl::box_dw(box()) - (vscrollbarVisible ? scrollSize : 0),
				scrollSize);
			int windowWidth = w() - (vscrollbarVisible ? scrollSize : 0);
			setScroll(m_hscrollbar, (int)m_hscrollbar.value(), windowWidth, contentWidth);
		}
		else
		{
			m_hscrollbar.hide();
			m_hscrollbar.value(0);
		}

		if (vscrollbarVisible)
		{
			int windowHeight = h() - m_headersHeight - (hscrollbarVisible ? scrollSize : 0);
			m_vscrollbar.show();
			m_vscrollbar.resize(x() + w() - scrollSize - Fl::box_dx(box()),
				y() + Fl::box_dy(box()) + m_headersHeight,
				scrollSize,
				h() - Fl::box_dh(box()) - m_headersHeight - (hscrollbarVisible ? scrollSize : 0));
			setScroll(m_vscrollbar, (int)m_vscrollbar.value(), windowHeight, contentHeight);
		}
		else
		{
			m_vscrollbar.hide();
			m_vscrollbar.value(0);
		}
	}
	else
	{
		m_hscrollbar.hide();
		m_hscrollbar.value(0);

		int totalHeight = m_itemsBBoxY + (2 * m_margin);
		if (totalHeight > h())
		{
			m_vscrollbar.show();
			m_vscrollbar.resize(x() + w() - scrollSize - Fl::box_dx(box()), y() + Fl::box_dy(box()), scrollSize, h() - Fl::box_dh(box()));
			setScroll(m_vscrollbar, (int)m_vscrollbar.value(), h(), totalHeight);
		}
		else
		{
			m_vscrollbar.hide();
			m_vscrollbar.value(0);
		}
	}
}

void Fle_Listview::recalc_item_column_width()
{
	int W = 0;
	switch (get_display_mode())
	{
	default:
		m_columnWidth = 0;
		break;
	case FLE_LISTVIEW_DISPLAY_DETAILS:
		m_columnWidth = w() - Fl::scrollbar_size() - (2 * m_margin);
		for (int i = 0; i < m_propertyOrder.size(); i++)
		{
			m_columnWidth -= get_property_header_width(m_propertyOrder[i]);
		}

		break;
	case FLE_LISTVIEW_DISPLAY_SMALL_ICONS:
	case FLE_LISTVIEW_DISPLAY_LIST:
		m_columnWidth = 0;
		for (int i = 0; i < m_items.size(); i++)
		{
			Fle_Listview_Item* item = m_items[i];

			W = item->get_label_width() + 16;

			if (W > m_columnWidth) m_columnWidth = W;
		}

		if (m_columnWidth > 200) m_columnWidth = 200;
		break;
	}
}

bool Fle_Listview::is_item_visible(int index)
{
	Fle_Listview_Item* item = get_item(index);

	if(item == nullptr) return false;

    if(m_displayMode == FLE_LISTVIEW_DISPLAY_ICONS || m_displayMode == FLE_LISTVIEW_DISPLAY_DETAILS ||
	   m_displayMode == FLE_LISTVIEW_DISPLAY_SMALL_ICONS || m_displayMode == FLE_LISTVIEW_DISPLAY_TOOLBOX)
	{
		return intersect_y(item->y(), item->y() + item->h(), y(), y() + h());
	}
	else if(m_displayMode == FLE_LISTVIEW_DISPLAY_LIST)
		return intersect_x(item->x(), item->x() + item->w(), x(), x() + w());

	return false;
}

void Fle_Listview::set_focused(Fle_Listview_Item* item, bool focused)
{
	if (!item) return;

	std::vector<Fle_Listview_Item*>::iterator it = std::find(m_items.begin(), m_items.end(), item);
	if (it == m_items.end()) return;

	int index = (int)std::distance(m_items.begin(), it);

	if (focused)
	{
		set_focused(index);
	}
	else if (index == m_focusedItem)
	{
		set_focused(-1);
	}
	else
	{
		item->set_focus(false);
		listview_redraw();
	}
}

void Fle_Listview::set_focused(int item)
{
	if (item < -1 || item >= (int)m_items.size()) return;

	if (item == m_focusedItem)
	{
		if (item >= 0) ensure_item_visible(m_items[item]);
		return;
	}

	// Unfocus current
	if (m_focusedItem >= 0 && m_focusedItem < (int)m_items.size())
		m_items[m_focusedItem]->set_focus(false);

	// Focus selected
	m_focusedItem = item;

	if(m_focusedItem == -1)
	{
		listview_redraw();
		return;
	}

	Fle_Listview_Item* i = m_items[item];
	i->set_focus(true);

	ensure_item_visible(i);
}

void Fle_Listview::handle_user_selection(Fle_Listview_Item* item, bool selected, bool scrollTo, bool keepSelected)
{
	if (!item) return;

	std::vector<Fle_Listview_Item*>::iterator itemIt = std::find(m_items.begin(), m_items.end(), item);
	if (itemIt == m_items.end()) return;

	bool ctrl = Fl::event_ctrl();
	bool shift = Fl::event_shift();
	int index = (int)std::distance(m_items.begin(), itemIt);

	if (!keepSelected && (single_selection() || (!ctrl && !shift)))
	{
		deselect_all(selected ? index : -1);
	}

	if(shift && (m_lastSelectedItem < 0 || m_lastSelectedItem >= (int)m_items.size()))
		m_lastSelectedItem = index;

	if (shift && !single_selection())
	{
		int rangeMin = std::min(m_lastSelectedItem, index);
		int rangeMax = std::max(m_lastSelectedItem, index);

		for (std::vector<int>::iterator it = m_selected.begin(); it != m_selected.end();)
		{
			if (*it >= rangeMin && *it <= rangeMax)
			{
				// Keep this selected
				it++;
				continue;
			}

			Fle_Listview_Item* selectedItem = get_item(*it);
			selectedItem->set_selected(false);

			if (when() & FL_WHEN_CHANGED)
				do_callback_for_item(selectedItem, FLE_LISTVIEW_REASON_DESELECTED);

			it = m_selected.erase(it);
			if(it == m_selected.end()) break;
		}
		// "Bridge" from the last selected to currently selected
		for (int i = rangeMin; i <= rangeMax; i++)
		{
			select_item(i, true);
		}
	}
	else
	{
		select_item(index, selected);
		m_lastSelectedItem = index;
	}

	if(scrollTo)
		set_focused(index);
	
	listview_redraw();
}

void Fle_Listview::set_details_mode(int mode)
{
	int oldState = m_state;
	
	m_state &= ~FLE_LISTVIEW_DETAILS_NONE;
	m_state &= ~FLE_LISTVIEW_DETAILS_LINES;
	m_state &= ~FLE_LISTVIEW_DETAILS_HIGHLIGHT;

	int detailsMode = 0;
	if (mode == 0)
		detailsMode = FLE_LISTVIEW_DETAILS_NONE;
	else if (mode == 1)
		detailsMode = FLE_LISTVIEW_DETAILS_LINES;
	else if (mode == 2)
		detailsMode = FLE_LISTVIEW_DETAILS_HIGHLIGHT;
	else
		detailsMode = mode & (FLE_LISTVIEW_DETAILS_NONE | FLE_LISTVIEW_DETAILS_LINES | FLE_LISTVIEW_DETAILS_HIGHLIGHT);

	if (detailsMode == 0) detailsMode = FLE_LISTVIEW_DETAILS_HIGHLIGHT;
	m_state |= detailsMode;

	if (oldState != m_state) listview_redraw();
}

int Fle_Listview::get_details_mode() const
{
	return m_state & FLE_LISTVIEW_DETAILS_NONE ? 0 : m_state & FLE_LISTVIEW_DETAILS_LINES ? 1 : 2;
}

void Fle_Listview::set_headers_color(Fl_Color c)
{
	m_headersColor = c;
	listview_redraw();
}

void Fle_Listview::single_selection(bool s)
{
	if (s)
	{
		m_state |= FLE_LISTVIEW_SINGLE_SELECTION;
	}
	else
		m_state &= ~FLE_LISTVIEW_SINGLE_SELECTION;
}

void Fle_Listview::add_property_name(std::string name)
{
	m_propertyDisplayNames.push_back(std::move(name));
	listview_redraw();
}

void Fle_Listview::set_property_order(std::vector<int> order)
{
	m_propertyOrder = std::move(order);
	m_state |= FLE_LISTVIEW_NEEDS_ARRANGING;

	listview_redraw();
}

const std::vector<int>& Fle_Listview::get_property_order() const
{
	return m_propertyOrder;
}

void Fle_Listview::set_property_widths(std::vector<int> widths)
{
	m_propertyHeaderMinWidths.assign(widths.size(), 0);
	m_propertyHeaderWidths = std::move(widths);
	m_state |= FLE_LISTVIEW_NEEDS_ARRANGING;
	listview_redraw();
}

int Fle_Listview::get_property_header_width(int property) const
{
	if (property < 0 || property >= (int)m_propertyHeaderWidths.size()) return 0;
	return m_propertyHeaderWidths[property];
}

void Fle_Listview::set_margin(int m)
{
	m_margin = m;

	arrange_items();
}

int Fle_Listview::get_margin() const
{
	return m_margin;
}

int Fle_Listview::get_item_column_width() const
{
	return m_columnWidth;
}

bool Fle_Listview::single_selection() const
{
	return m_state & FLE_LISTVIEW_SINGLE_SELECTION;
}

void Fle_Listview::dnd(bool dnd)
{
	if(dnd)
	{
		m_state |= FLE_LISTVIEW_DND;
	}
	else
		m_state &= ~FLE_LISTVIEW_DND;
}

void Fle_Listview::item_tooltips(bool tooltips)
{
	if(tooltips)
	{
		m_state |= FLE_LISTVIEW_ITEM_TOOLTIPS;

		copy_tooltip("FLEET!!!");
	}
	else
		m_state &= ~FLE_LISTVIEW_ITEM_TOOLTIPS;
}

void Fle_Listview::do_callback_for_item(Fle_Listview_Item* item, Fle_Listview_Reason reason)
{
	m_callbackItem = item;
	do_callback((Fl_Callback_Reason)reason);
}

void Fle_Listview::listview_redraw()
{
	if(m_state & FLE_LISTVIEW_REDRAW) redraw();
}

void Fle_Listview::sort_items(bool ascending, int property)
{
	// Remove focus and selections
	set_focused(-1);

	m_lastSelectedItem = -1;

	deselect_all();

	std::sort(m_items.begin(), m_items.end(), [property, ascending](Fle_Listview_Item* a, Fle_Listview_Item* b) { return ascending ? b->is_greater(a, property) : a->is_greater(b, property); });

	m_state |= ascending ? FLE_LISTVIEW_SORTED_ASCENDING : FLE_LISTVIEW_SORTED_DESCENDING;
	m_state &= ascending ? ~FLE_LISTVIEW_SORTED_DESCENDING : ~FLE_LISTVIEW_SORTED_ASCENDING;
	m_sortedByProperty = property;

	arrange_items();
}

int Fle_Listview::get_sort_direction() const
{
	if (m_state & FLE_LISTVIEW_SORTED_DESCENDING) return 0;
	if (m_state & FLE_LISTVIEW_SORTED_ASCENDING) return 1;

	return -1;
}

int Fle_Listview::get_sorted_by_property() const
{
	return m_sortedByProperty;
}

void Fle_Listview::draw_background()
{
	fl_draw_box(box(), x(), y(), w(), h(), color());
}

void Fle_Listview::draw()
{
	if(m_state & FLE_LISTVIEW_INDICES_INVALIDATED)
	{
		set_focused(-1);
		deselect_all();
		m_lastSelectedItem = -1;
		m_state &= ~FLE_LISTVIEW_INDICES_INVALIDATED;
	}
	Fle_Listview_Display_Mode mode = get_display_mode();

	draw_background();

	if (m_state & FLE_LISTVIEW_NEEDS_ARRANGING)
		arrange_items();

	if (mode == FLE_LISTVIEW_DISPLAY_DETAILS)
	{
		// Draw header
		int prevWidth = 0;
		// At this point in time the scrollbar may or may not be visible
		// need to check if it WILL be visible

		fl_font(labelfont(), labelsize());
		int horScroll = m_hscrollbar.value();

		fl_push_clip(x(), y(), w(), m_headersHeight);
		for (int i = 0; i < m_propertyOrder.size(); i++)
		{
			int prop = m_propertyOrder[i];
			int	propWidth = get_property_header_width(prop);

			int W = propWidth;
			if(i == m_propertyOrder.size() - 1)
			{
				W = w() - prevWidth;
				if(m_hscrollbar.visible())
					W += m_hscrollbar.value();
			}

			fl_draw_box(m_clickedOnPropertyHeader == prop ? FL_DOWN_BOX : FL_UP_BOX, x() + prevWidth - horScroll, y(), (prevWidth == 0 ? m_margin : 0) + W, m_headersHeight, m_headersColor);
			if(prevWidth == 0)
			{
				prevWidth += m_margin;
			}
			fl_color(labelcolor());
			const char* displayName = (prop >= 0 && prop < (int)m_propertyDisplayNames.size()) ? m_propertyDisplayNames[prop].c_str() : "";
			fl_draw(displayName, x() + prevWidth + 4 - horScroll, y(), W, m_headersHeight, FL_ALIGN_LEFT);
			
			if (m_sortedByProperty == prop && W > 20)
			{
				fl_draw(get_sort_direction() == 1 ? "⮝" : "⮟", x()  + prevWidth - horScroll - 4, y(), W, m_headersHeight, FL_ALIGN_RIGHT);
			}
			
			prevWidth += propWidth;
		}
		fl_pop_clip();

		fl_push_clip(x(), y() + m_headersHeight, w(), h() - m_headersHeight);
	}
	else
	{
		fl_push_clip(x(), y(), w(), h());
	}

	
	// Draw all items
	fl_font(labelfont(), labelsize());
	for (int i = 0; i < m_items.size(); i++)
		if(is_item_visible(i))
			m_items[i]->draw_item(i);


	// Draw frame
	if(box() != FL_FLAT_BOX)
	{
		if (mode == FLE_LISTVIEW_DISPLAY_DETAILS)
		{
 			fl_draw_box(fl_frame(box()), x(), y() + m_headersHeight, w(), h() - m_headersHeight, color());
		}
		else
		{
			fl_draw_box(fl_frame(box()), x(), y(), w(), h(), color());
		}
	}

	// Draw focus rectangle
	if (Fl::focus() == this && m_focusedItem >= 0 && m_focusedItem < (int)m_items.size())
	{
		Fle_Listview_Item *item = m_items[m_focusedItem];
		Fl_Color c = item->is_selected() ? FL_SELECTION_COLOR : color();
		int X, Y, W, H;
		if(m_displayMode == FLE_LISTVIEW_DISPLAY_ICONS)
		{
			item->get_text_xywh(X, Y, W, H);
		}
		else if(m_displayMode == FLE_LISTVIEW_DISPLAY_DETAILS)
		{
			X = x() + Fl::box_dx(box());
			Y = item->y();
			W = Fl::box_dx(box()) * -2 + w();
			if(m_vscrollbar.visible())
				W -= Fl::scrollbar_size();
				
			H = 20;
		}
		else
		{
			X = item->x();
			Y = item->y();
			W = item->w();
			H = item->h();
		}
		draw_focus(FL_FLAT_BOX, X, Y, W, H, c);
	}

	fl_pop_clip();

	// Draw scrollbars
	draw_children();

	// If both scrollbars visible, draw a box where they meet
	if(m_hscrollbar.visible() && m_vscrollbar.visible())
	{
		fl_draw_box(FL_FLAT_BOX, m_hscrollbar.x() + m_hscrollbar.w(), m_vscrollbar.y() + m_vscrollbar.h(), Fl::scrollbar_size(), Fl::scrollbar_size(), FL_BACKGROUND_COLOR);
	}
}

void Fle_Listview::add_item(Fle_Listview_Item* item)
{
	if (!item) return;

	m_items.push_back(item);
	item->m_listview = this;
	item->set_display_mode(get_display_mode());

	m_state &= ~FLE_LISTVIEW_SORTED_ASCENDING;
	m_state &= ~FLE_LISTVIEW_SORTED_DESCENDING;
	m_sortedByProperty = -2;

	m_state |= FLE_LISTVIEW_NEEDS_ARRANGING;

	if(when() & FL_WHEN_CHANGED) do_callback_for_item(item, FLE_LISTVIEW_REASON_ADDED);

	listview_redraw();
}

void Fle_Listview::insert_item(Fle_Listview_Item* item, int index)
{
	if (!item || index < 0 || index > (int)m_items.size()) return;

	m_items.insert(m_items.begin() + index, item);
	item->m_listview = this;
	item->set_display_mode(get_display_mode());

	for(int& selected : m_selected)
	{
		if (selected >= index) selected++;
	}
	if (m_focusedItem >= index) m_focusedItem++;
	if (m_lastSelectedItem >= index) m_lastSelectedItem++;

	m_state &= ~FLE_LISTVIEW_SORTED_ASCENDING;
	m_state &= ~FLE_LISTVIEW_SORTED_DESCENDING;
	m_sortedByProperty = -2;

	m_state |= FLE_LISTVIEW_NEEDS_ARRANGING;

	if (when() & FL_WHEN_CHANGED) do_callback_for_item(item, FLE_LISTVIEW_REASON_ADDED);

	listview_redraw();
}

void Fle_Listview::remove_item(Fle_Listview_Item* item)
{
	if (!item) return;

	std::vector<Fle_Listview_Item*>::iterator it = std::find(m_items.begin(), m_items.end(), item);
	if (it == m_items.end()) return;

	int index = (int)std::distance(m_items.begin(), it);

	if (m_focusedItem == index)
	{
		set_focused(-1);
	}
	else if (m_focusedItem > index)
	{
		m_focusedItem--;
	}

	for(std::vector<int>::iterator sit = m_selected.begin(); sit != m_selected.end();)
	{
		if (*sit == index)
		{
			sit = m_selected.erase(sit);
		}
		else
		{
			if (*sit > index) (*sit)--;
			sit++;
		}
	}

	if (m_lastSelectedItem == index) m_lastSelectedItem = -1;
	else if (m_lastSelectedItem > index) m_lastSelectedItem--;
	if (m_lastAtItem == item) m_lastAtItem = nullptr;

	item->set_selected(false);
	item->set_focus(false);
	m_items.erase(it);

	m_state |= FLE_LISTVIEW_NEEDS_ARRANGING;

	if (when() & FL_WHEN_CHANGED) do_callback_for_item(item, FLE_LISTVIEW_REASON_REMOVED);

	listview_redraw();
}

void Fle_Listview::remove_item(int index)
{
	if (index < 0 || index >= (int)m_items.size()) return;

	Fle_Listview_Item* item = get_item(index);
	remove_item(item);

	delete item;
}

void Fle_Listview::remove_selected()
{
	set_redraw(false);
	std::vector<int> selected = get_selected();
	deselect_all();
	std::sort(selected.begin(), selected.end(), [](int a, int b) { return a > b; });
	set_focused(-1);
	for (int i = 0; i < (int)selected.size(); i++)
	{
		if (selected[i] >= 0 && selected[i] < (int)m_items.size())
			remove_item(selected[i]);
	}
	set_redraw(true);
	listview_redraw();
}

void Fle_Listview::clear_items()
{
	set_redraw(false);
	for(Fle_Listview_Item* item : m_items)
	{
		delete item;
	}
	m_state &= ~FLE_LISTVIEW_INDICES_INVALIDATED;
	m_state &= ~FLE_LISTVIEW_NEEDS_ARRANGING;
	m_items.clear();
	m_selected.clear();
	m_itemsBBoxX = 0;
	m_itemsBBoxY = 0;
	m_vscrollbar.value(0);
	m_hscrollbar.value(0);
	m_vscrollbar.hide();
	m_hscrollbar.hide();
	m_focusedItem = -1;
	m_lastSelectedItem = -1;
	m_clickedOnPropertyHeader = -1;
	m_lastAtItem = nullptr;
	m_callbackItem = nullptr;
	set_redraw(true);
	listview_redraw();
}

void Fle_Listview::deselect_all(int otherThan)
{
	if(m_selected.size() == 0) return;
	bool oldRedraw = (m_state & FLE_LISTVIEW_REDRAW) != 0;
	set_redraw(false);
	for(std::vector<int>::iterator it = m_selected.begin(); it != m_selected.end();)
	{
		if (*it == otherThan) 
		{
			it++;
			continue;
		}

		int index = *it;
		it = m_selected.erase(it);

		if (index < 0 || index >= (int)m_items.size()) continue;

		Fle_Listview_Item* item = get_item(index);
		item->set_selected(false);
		if (when() & FL_WHEN_CHANGED)
		{
			do_callback_for_item(item, FLE_LISTVIEW_REASON_DESELECTED);
		}
	}
	set_redraw(oldRedraw);

	listview_redraw();
}

void Fle_Listview::invert_selection()
{
	bool oldRedraw = (m_state & FLE_LISTVIEW_REDRAW) != 0;
	set_redraw(false);
	for (int i = 0; i < (int)m_items.size(); i++)
	{
		select_item(i, !m_items[i]->is_selected());
	}
	set_redraw(oldRedraw);
	listview_redraw();
}

void Fle_Listview::select_item(int index, bool selected)
{
	if (index < 0 || index >= (int)m_items.size()) return;
	Fle_Listview_Item* item = get_item(index);

	if (!selected)
	{
		if (!item->is_selected()) return;

		m_selected.erase(std::find(m_selected.begin(), m_selected.end(), index));
		item->set_selected(false);
		if(when() & FL_WHEN_CHANGED)
		{
			do_callback_for_item(item, FLE_LISTVIEW_REASON_DESELECTED);
		}
		listview_redraw();
		return;
	}

	bool wasSelected = item->is_selected();
	item->set_selected(true);

	if (std::find(m_selected.begin(), m_selected.end(), index) == m_selected.end())
	{
		m_selected.push_back(index);
	}

	if(when() & FL_WHEN_CHANGED)
	{
		if (wasSelected)
		{
			do_callback_for_item(item, FLE_LISTVIEW_REASON_RESELECTED);
		}
		else
		{
			do_callback_for_item(item, FLE_LISTVIEW_REASON_SELECTED);
		}
	}
	listview_redraw();
}

void Fle_Listview::select_item(Fle_Listview_Item* item, bool selected)
{
	if (!item) return;

	std::vector<Fle_Listview_Item*>::iterator it = std::find(m_items.begin(), m_items.end(), item);
	if (it == m_items.end()) return;

	select_item((int)std::distance(m_items.begin(), it), selected);
}

int Fle_Listview::get_item_count() const
{
	return m_items.size();
}

int Fle_Listview::get_selected_count() const
{
	return m_selected.size();
}

Fle_Listview_Display_Mode Fle_Listview::get_display_mode() const
{
	return m_displayMode;
}

Fle_Listview_Item* Fle_Listview::get_item(int index) const
{
	return m_items[index];
}

Fle_Listview_Item* Fle_Listview::get_item_at(int X, int Y) const
{
	if (get_display_mode() == FLE_LISTVIEW_DISPLAY_DETAILS && Y < y() + m_headersHeight)
		return nullptr;

	for (Fle_Listview_Item* item : m_items)
	{
		if(Y >= item->y() && Y < item->y() + item->h())
		{
			if(m_displayMode == FLE_LISTVIEW_DISPLAY_DETAILS)
				return item;
			if(X >= item->x() && X < item->x() + item->w())
				return item;
		}
	}

	return nullptr;
}

Fle_Listview_Item* Fle_Listview::get_item_drag_at(int x, int y) const
{
	Fle_Listview_Item* item = get_item_at(x, y);
	
	if (item && item->is_inside_drag_area(x, y))
		return item;

	return nullptr;
}

Fle_Listview_Item* Fle_Listview::get_callback_item() const
{
	return m_callbackItem;
}

const std::vector<int>& Fle_Listview::get_selected() const
{
	return m_selected;
}

void Fle_Listview::set_display_mode(Fle_Listview_Display_Mode mode)
{
	if (mode == m_displayMode) return;

	m_displayMode = mode;
	m_clickedOnPropertyHeader = -1;
	m_resizingHeaderProperty = -2;
	m_itemDrag = false;

	m_vscrollbar.value(0);
	m_hscrollbar.value(0);

	for (int i = 0; i < m_items.size(); i++)
	{
		m_items[i]->set_display_mode(mode);
	}

	arrange_items();
}

void Fle_Listview::ensure_item_visible(int item)
{
	if (item < 0 || item >= (int)m_items.size()) return;
	ensure_item_visible(get_item(item));
}

void Fle_Listview::ensure_item_visible(Fle_Listview_Item* item)
{
	if (!item) return;

	int scrollX = m_hscrollbar.value();
	int scrollY = m_vscrollbar.value();

	Fle_Listview_Display_Mode mode = get_display_mode();

	if (mode == FLE_LISTVIEW_DISPLAY_LIST)
	{
		int left = x() + m_margin;
		int right = x() + w() - m_margin;
		if (item->x() < left)
		{
			m_hscrollbar.value(scrollX + item->x() - left);
		}
		else if(item->x() + item->w() > right)
		{
			m_hscrollbar.value(scrollX + item->x() + item->w() - right);
		}
	}
	else
	{
		int top = y() + (mode == FLE_LISTVIEW_DISPLAY_DETAILS ? m_headersHeight : 0);
		int bottom = y() + h() - ((mode == FLE_LISTVIEW_DISPLAY_DETAILS && m_hscrollbar.visible()) ? Fl::scrollbar_size() : 0);
		if (item->y() < top)
		{
			m_vscrollbar.value(scrollY + item->y() - top);
		}
		else if (item->y() + item->h() > bottom)
		{
			m_vscrollbar.value(scrollY + item->y() + item->h() - bottom);
		}
	}

	update_scrollbars();
	listview_redraw();
}

void Fle_Listview::set_redraw(bool redraw)
{
	if (redraw)
	{
		m_state |= FLE_LISTVIEW_REDRAW;
	}
	else
		m_state &= ~FLE_LISTVIEW_REDRAW;

}

int Fle_Listview::handle(int e)
{
	if (e == FL_ENTER) return 1;
	if (e == FL_LEAVE)
	{
		m_lastAtItem = nullptr;
		Fl_Tooltip::enter(nullptr);
		return 1;
	}

	int ret = Fl_Group::handle(e);

	if(ret != 0) return ret;

	int ex = Fl::event_x();
	int ey = Fl::event_y();
	int gridX, gridY;

	Fle_Listview_Item* atItem = get_item_at(ex, ey);

	if (item_tooltips() && m_lastAtItem != atItem)
	{
		m_lastAtItem = atItem;
		Fl_Tooltip::enter(nullptr);
		if(atItem)
		{
			copy_tooltip(atItem->get_tooltip().c_str());
			Fl_Tooltip::enter(this);
		}
		else
		{
			copy_tooltip("");
		}
	}

	if (dnd())
	{
		if (e == FL_DND_ENTER || e == FL_DND_DRAG || e == FL_DND_RELEASE)
			return 1;

		if(e == FL_PASTE)
		{
			if (when() & FL_WHEN_CHANGED)
			{
				do_callback((Fl_Callback_Reason)FLE_LISTVIEW_REASON_DND_END);
			}
			return 1;
		}
	}
	if (e == FL_PUSH)
	{
		bool inHeader = m_displayMode == FLE_LISTVIEW_DISPLAY_DETAILS &&
			ex > x() && ex < x() + w() && ey > y() && ey <= y() + m_headersHeight;

		if(Fl::focus() != this)
		{
			Fl::focus(this);
		}

		m_itemDrag = false;
		if (!inHeader)
		{
			if (atItem)
			{
				if (dnd() && atItem->is_inside_drag_area(ex, ey) && atItem->is_selected() && !Fl::event_ctrl())
				{
					m_itemDrag = true;
				}
				bool selected = true;
				if (atItem->is_selected() && Fl::event_ctrl()) selected = false;
				handle_user_selection(atItem, selected, true, m_itemDrag);
			}
			else if (m_displayMode != FLE_LISTVIEW_DISPLAY_TOOLBOX && !Fl::event_ctrl()) // Always keep one tool selected
			{
				// Clear selection
				deselect_all();
			}
		}

		if (m_clickedOnPropertyHeader != -1)
		{
			m_clickedOnPropertyHeader = -1;
			listview_redraw();
		}

		// Resize header bars by dragging
		m_resizingHeaderProperty = -2;
		if (inHeader)
		{
			int prevWidth = m_margin;
			int hscrollval = m_hscrollbar.visible() ? m_hscrollbar.value() : 0;

			for (int i = 0; i < m_propertyOrder.size(); i++)
			{
				int prop = m_propertyOrder[i];
				int propWidth = get_property_header_width(prop);

				if (i != m_propertyOrder.size() - 1 && Fl::event_inside(x() + prevWidth + propWidth - 4 - hscrollval, y(), 6, m_headersHeight))
				{
					m_resizingHeaderProperty = prop;
					window()->cursor(FL_CURSOR_WE);
					break;
				}

				int hitWidth = propWidth;
				if (i == m_propertyOrder.size() - 1)
				{
					hitWidth = w() - prevWidth + hscrollval;
					if (hitWidth < 0) hitWidth = 0;
				}

				if(Fl::event_inside(x() + prevWidth - hscrollval, y(), hitWidth, m_headersHeight))
				{
					m_clickedOnPropertyHeader = prop;
					listview_redraw();
					return 1;
				}

				prevWidth += propWidth;
			}
		}

		// Selection box
		m_dragX = ex;
		m_dragY = ey;
		m_lastGridX = -1;
		m_lastGridY = -1;

		get_grid_xy_at(ex, ey, gridX, gridY);

		return 1;
	}
	else if (e == FL_MOUSEWHEEL)
	{
		if (get_display_mode() == FLE_LISTVIEW_DISPLAY_LIST && m_hscrollbar.visible())
		{
			int maxScroll = std::max(0, m_itemsBBoxX + (2 * m_margin) - w());
			int scrollTo = m_hscrollbar.value() + Fl::event_dy() * 10;
			if(scrollTo < 0) scrollTo = 0;
			if(scrollTo > maxScroll) scrollTo = maxScroll;

			m_hscrollbar.value(scrollTo);
		}
		else if(m_vscrollbar.visible())
		{
			int maxScroll = std::max(0, m_itemsBBoxY + (2 * m_margin) - h());
			int scrollTo = m_vscrollbar.value() + Fl::event_dy() * 5;
			if(scrollTo < 0) scrollTo = 0;
			if(scrollTo > maxScroll) scrollTo = maxScroll;

			m_vscrollbar.value(scrollTo);
		}
		listview_redraw();
		return 1;
	}
	else if (e == FL_DRAG)
	{
		int scrollTo = 0;
		get_grid_xy_at(ex, ey, gridX, gridY);

		if(get_display_mode() == FLE_LISTVIEW_DISPLAY_LIST && m_hscrollbar.visible())
		{
			int maxScroll = std::max(0, m_itemsBBoxX + (2 * m_margin) - w());
			if (ex > x() + w())
			{
				scrollTo = m_hscrollbar.value() + 3;
				if (scrollTo <= maxScroll)
				{
					m_hscrollbar.value(scrollTo);
					m_dragX -= 3;
					update_scrollbars();
					listview_redraw();
				}
			}
			if (ex < x())
			{
				scrollTo = m_hscrollbar.value() - 3;
				if (scrollTo >= 0)
				{
					m_hscrollbar.value(scrollTo);
					m_dragX += 3;
					update_scrollbars();
					listview_redraw();
				}
			}
		}
		else if(m_resizingHeaderProperty != -2)
		{
			// Resize property header
			int diff = m_dragX - ex;
			int prop = m_resizingHeaderProperty;
			bool validProp = prop >= 0 && prop < (int)m_propertyHeaderWidths.size() &&
				prop < (int)m_propertyHeaderMinWidths.size();
			if(validProp && diff != 0 && m_propertyHeaderWidths[prop] - diff >= m_propertyHeaderMinWidths[prop])
			{
				m_propertyHeaderWidths[prop] -= diff;
				m_dragX = ex;
				m_dragY = ey;
				recalc_item_column_width();
				update_scrollbars();
				listview_redraw();
				return 1;
			}
		}

		int maxScrollY = std::max(0, m_itemsBBoxY + (2 * m_margin) - h());
		if (ey > y() + h())
		{
			scrollTo = m_vscrollbar.value() + 3;
			if (scrollTo <= maxScrollY)
			{
				m_vscrollbar.value(scrollTo);
				m_dragY -= 3;
				update_scrollbars();
				listview_redraw();
			}
		}
		if (ey < y())
		{
			scrollTo = m_vscrollbar.value() - 3;
			if (scrollTo >= 0)
			{
				m_vscrollbar.value(scrollTo);
				m_dragY += 3;
				update_scrollbars();
				listview_redraw();
			}
		}

		if (m_resizingHeaderProperty == -2 &&
			(std::abs(m_dragX - ex) >= 6 || std::abs(m_dragY - ey) >= 6) &&
			(m_itemDrag || !single_selection()))
		{
			if(gridX != m_lastGridX || gridY != m_lastGridY)
			{
				if (m_itemDrag)
				{
					// Start drag of selected items
					if (when() & FL_WHEN_CHANGED)
					{
						do_callback((Fl_Callback_Reason)FLE_LISTVIEW_REASON_DND_START);
						Fl::dnd();

						return 1;
					}
				}
				else
				{
					drag_select(m_dragX, m_dragY, ex, ey);
					window()->make_current();
					listview_redraw();
					m_lastGridX = gridX;
					m_lastGridY = gridY;
				}
			}

			window()->make_current();
			fl_overlay_rect(m_dragX, m_dragY, ex - m_dragX, ey - m_dragY);

			return 1;
		}
	}
	else if (e == FL_RELEASE)
	{
		window()->make_current();
		fl_overlay_clear();

		if (m_itemDrag)
		{
			deselect_all(m_lastSelectedItem);
		}
		m_itemDrag = false;

		if (m_clickedOnPropertyHeader != -1)
		{
			m_clickedOnPropertyHeader = -1;
			listview_redraw();
		}

		// Check for clicks on headers
		if (m_resizingHeaderProperty == -2 && get_display_mode() == FLE_LISTVIEW_DISPLAY_DETAILS)
		{
			if (ex > x() && ex < x() + w() && ey > y() && ey <= y() + m_headersHeight)
			{
				int prevWidth = m_margin;
				int hscroll = 0;
				if(m_hscrollbar.visible())
					hscroll = m_hscrollbar.value();

				for (int i = 0; i < m_propertyOrder.size(); i++)
				{
					int prop = m_propertyOrder[i];
					int propWidth = get_property_header_width(prop);

					if(i == m_propertyOrder.size() - 1)
					{
						propWidth = w() - prevWidth + hscroll;
						if (propWidth < 0) propWidth = 0;
					}

					if (Fl::event_inside(x() + prevWidth - hscroll, y(), propWidth, m_headersHeight))
					{
						// Clicked on a property
						if (m_sortedByProperty == prop)
						{
							sort_items(m_state & FLE_LISTVIEW_SORTED_DESCENDING, prop);
						}
						else
							sort_items(true, prop);
						return 1;
					}

					prevWidth += get_property_header_width(prop);
				}
			}
		}
		if (m_resizingHeaderProperty != -2)
		{
			window()->cursor(FL_CURSOR_DEFAULT);
			m_resizingHeaderProperty = -2;

			return 1;
		}
	}
	else if (e == FL_FOCUS)
	{
		if(m_items.size() > 0 && m_focusedItem == -1)
		{
			set_focused(0);
		}
		return 1;
	}
	else if(e == FL_UNFOCUS)
	{
		redraw();
		return 1;
	}
	else if (e == FL_KEYDOWN && Fl::focus() == this)
	{
		switch (Fl::event_key())
		{
		case FL_Up:
		case FL_Down:
		case FL_Right:
		case FL_Left:
			keyboard_select(Fl::event_key());
			return 1;
			break;
		case ' ':
			if(m_focusedItem >= 0 && m_focusedItem < (int)m_items.size())
			{
				handle_user_selection(m_items[m_focusedItem], true, true, false);
				return 1;
			}
			break;
		case 'a':
			if (Fl::event_ctrl() && !single_selection())
			{
				for (int i = 0; i < (int)m_items.size(); i++)
				{
					select_item(i, true);
				}
				return 1;
			}
			break;
		case 'i':
			if (Fl::event_ctrl() && !single_selection())
			{
				invert_selection();
				return 1;
			}
			break;
		}
	}

	return ret;
}

void Fle_Listview::resize(int X, int Y, int W, int H)
{
	Fl_Widget::resize(X, Y, W, H);

	arrange_items();
}
