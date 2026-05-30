// Добавление элемента в B-дерево     O(logN)




std::pair<btree_iterator, bool> insert(const tree_data_type& data)
{
    if (contains(data.first)) {
        return { find(data.first), false };
    }

    if (!_root) {

        _root = create_node();
        _root->_keys.push_back(data);
        ++_size;

        return { begin(), true };
    }

    auto split_res = insert_impl(_root, data);
    if (split_res) {

        auto& [up_key, right_node] = *split_res;
        btree_node* new_root = create_node();
        new_root->_keys.push_back(std::move(up_key));
        new_root->_pointers.push_back(_root);
        new_root->_pointers.push_back(right_node);
        _root = new_root;
    }
    return { find(data.first), true };
}

template <typename tkey, typename tvalue, comparator<tkey> compare, std::size_t t>
std::optional<std::pair<typename B_tree<tkey, tvalue, compare, t>::tree_data_type, typename B_tree<tkey, tvalue, compare, t>::btree_node*>>
B_tree<tkey, tvalue, compare, t>::insert_impl(btree_node* node, tree_data_type&& data)
{
    if (node->_pointers.empty()) {

        size_t pos = find_key_position(node, data.first);
        node->_keys.insert(node->_keys.begin() + pos, std::move(data));
        ++_size;

        if (node->_keys.size() > maximum_keys_in_node) {
            btree_node* new_node = create_node();
            size_t mid = t;
            auto up_key = std::move(node->_keys[mid]);
            new_node->_keys.assign(std::make_move_iterator(node->_keys.begin() + mid + 1),
                                   std::make_move_iterator(node->_keys.end()));
            node->_keys.erase(node->_keys.begin() + mid, node->_keys.end());
            return std::make_pair(std::move(up_key), new_node);
        }
        return std::nullopt;

    } else {
        size_t pos = find_key_position(node, data.first);
        btree_node* child = node->_pointers[pos];
        auto split_res = insert_impl(child, std::move(data));

        if (split_res) {
            auto& [up_key, right_node] = *split_res;
            node->_keys.insert(node->_keys.begin() + pos, std::move(up_key));
            node->_pointers.insert(node->_pointers.begin() + pos + 1, right_node);

            if (node->_keys.size() > maximum_keys_in_node) {
                btree_node* new_node2 = create_node();
                size_t mid = t;
                auto up_key2 = std::move(node->_keys[mid]);
                new_node2->_keys.assign(std::make_move_iterator(node->_keys.begin() + mid + 1),
                                        std::make_move_iterator(node->_keys.end()));
                new_node2->_pointers.assign(std::make_move_iterator(node->_pointers.begin() + mid + 1),
                                            std::make_move_iterator(node->_pointers.end()));
                node->_keys.erase(node->_keys.begin() + mid, node->_keys.end());
                node->_pointers.erase(node->_pointers.begin() + mid + 1, node->_pointers.end());
                return std::make_pair(std::move(up_key2), new_node2);
            }
        }
        return std::nullopt;
    }
}



// Удаление элемента из B-дерева    O(logN)



template <typename tkey, typename tvalue, comparator<tkey> compare, std::size_t t>
bool B_tree<tkey, tvalue, compare, t>::remove_key(const tkey& key)
{
    if (!_root) {
        return false;
    }

    bool removed = remove_from_node(_root, key);
    if (removed) {
        --_size;
    }

    if (_root && _root->_keys.empty() && !_root->_pointers.empty()) {
        btree_node* old_root = _root;
        _root = _root->_pointers[0];
        destroy_node(old_root);
    }

    return removed;
}


template <typename tkey, typename tvalue, comparator<tkey> compare, std::size_t t>
bool B_tree<tkey, tvalue, compare, t>::remove_from_node(btree_node* node, const tkey& key)
{
    size_t pos = find_key_position(node, key);
    bool found = (pos < node->_keys.size() && !compare_keys(key, node->_keys[pos].first) &&
                  !compare_keys(node->_keys[pos].first, key));

    if (found && node->_pointers.empty()) {
        node->_keys.erase(node->_keys.begin() + pos);
        return true;
    }

    if (found && !node->_pointers.empty()) {
        btree_node* predecessor = node->_pointers[pos];

        while (!predecessor->_pointers.empty()) {
            predecessor = predecessor->_pointers.back();
        }

        tree_data_type pred_key = predecessor->_keys.back();
        remove_from_node(node->_pointers[pos], pred_key.first);
        node->_keys[pos] = std::move(pred_key);
        return true;
    }

    if (!found && node->_pointers.empty()) {
        return false;
    }

    btree_node* child = node->_pointers[pos];

    if (child->_keys.size() == minimum_keys_in_node) {

        if (pos > 0 && node->_pointers[pos - 1]->_keys.size() > minimum_keys_in_node) {

            btree_node* left = node->_pointers[pos - 1];
            child->_keys.insert(child->_keys.begin(), node->_keys[pos - 1]);
            node->_keys[pos - 1] = left->_keys.back();
            left->_keys.pop_back();

            if (!left->_pointers.empty()) {
                child->_pointers.insert(child->_pointers.begin(), left->_pointers.back());
                left->_pointers.pop_back();
            }

        } else if (pos + 1 < node->_pointers.size() && node->_pointers[pos + 1]->_keys.size() > minimum_keys_in_node) {
            btree_node* right = node->_pointers[pos + 1];
            child->_keys.push_back(node->_keys[pos]);
            node->_keys[pos] = right->_keys.front();
            right->_keys.erase(right->_keys.begin());

            if (!right->_pointers.empty()) {
                child->_pointers.push_back(right->_pointers.front());
                right->_pointers.erase(right->_pointers.begin());
            }

        } else if (pos > 0) {
            btree_node* left = node->_pointers[pos - 1];
            left->_keys.push_back(node->_keys[pos - 1]);
            left->_keys.insert(left->_keys.end(), child->_keys.begin(), child->_keys.end());
            left->_pointers.insert(left->_pointers.end(), child->_pointers.begin(), child->_pointers.end());
            node->_keys.erase(node->_keys.begin() + pos - 1);
            node->_pointers.erase(node->_pointers.begin() + pos);
            destroy_node(child);
            child = left;

        } else if (pos + 1 < node->_pointers.size()) {
            btree_node* right = node->_pointers[pos + 1];
            child->_keys.push_back(node->_keys[pos]);
            child->_keys.insert(child->_keys.end(), right->_keys.begin(), right->_keys.end());
            child->_pointers.insert(child->_pointers.end(), right->_pointers.begin(), right->_pointers.end());
            node->_keys.erase(node->_keys.begin() + pos);
            node->_pointers.erase(node->_pointers.begin() + pos + 1);
            destroy_node(right);
        }
    }

    return remove_from_node(child, key);
}



// Добавление элемента в B+-дерево    O(logN)



template<typename tkey, typename tvalue, compator<tkey> compare, std::size_t t>
std::pair<typename BP_tree<tkey, tvalue, compare, t>::bptree_iterator, bool> BP_tree<tkey, tvalue, compare, t>::insert(
        tree_data_type &&data) {
    if (_root == nullptr) {
        _root = get_allocator().template new_object<bptree_node_term>();
        static_cast<bptree_node_term *>(_root)->_data.push_back(std::move(data));
        _size = 1;
        return {bptree_iterator(static_cast<bptree_node_term *>(_root), 0), true};
    }


    bptree_node_term *leaf = find_leaf(data.first);


    for (size_t i = 0; i < leaf->_data.size(); ++i) {
        if (!compare_keys(leaf->_data[i].first, data.first) && !compare_keys(data.first, leaf->_data[i].first)) {
            return {bptree_iterator(leaf, i), false};
        }
    }
    size_t pos = 0;
    while (pos < leaf->_data.size() && compare_keys(leaf->_data[pos].first, data.first)) {
        ++pos;
    }
    leaf->_data.insert(leaf->_data.begin() + pos, std::move(data));
    ++_size;
    if (leaf->_data.size() > maximum_keys_in_node) {
        split_node(leaf);
    }


    return {bptree_iterator(leaf, pos), true};
}



// Удаление элемента из В+-дерева     O(logN)



template<typename tkey, typename tvalue, comparator<tkey> compare, std::size_t t>
std::pair<typename BP_tree<tkey, tvalue, compare, t>::bptree_iterator, bool>
BP_tree<tkey, tvalue, compare, t>::erase(const tkey& key) {
    if (_root == nullptr) {
        return {bptree_iterator(nullptr, 0), false};
    }

    bptree_node_term* leaf = find_leaf(key);

    size_t pos = 0;
    bool found = false;
    for (; pos < leaf->_data.size(); ++pos) {
        if (!compare_keys(leaf->_data[pos].first, key) &&
            !compare_keys(key, leaf->_data[pos].first)) {
            found = true;
            break;
        }
    }
    if (!found) {
        return {bptree_iterator(nullptr, 0), false};
    }

    bptree_iterator next_iter = get_next_iterator(leaf, pos);

    // запоминаем, был ли удалён первый элемент листа
    bool was_first = (pos == 0);

    leaf->_data.erase(leaf->_data.begin() + pos);
    --_size;

    if (leaf == _root) {
        if (leaf->_data.empty()) {
            delete _root;
            _root = nullptr;
        }
        return {next_iter, true};
    }

    // Обновление разделителя в родителе, если удалили первый ключ
    if (was_first && !leaf->_data.empty()) {
        update_parent_separator(leaf, leaf->_data[0].first);
    }

    if (leaf->_data.size() < minimum_keys_in_node) {
        // fix_underflow вернёт актуальный итератор, т.к. структура меняется
        auto [new_leaf, corrected_next_iter] = fix_underflow(leaf, next_iter);
        return {corrected_next_iter, true};
    }

    return {next_iter, true};
}



// Добавление элемента в B*-дерево    O(logN)



template<typename tkey, typename tvalue, comparator<tkey> compare, std::size_t t>
std::pair<typename BP_tree<tkey, tvalue, compare, t>::bptree_iterator, bool>
BP_tree<tkey, tvalue, compare, t>::insert(tree_data_type &&data) {
    // пустое дерево
    if (_root == nullptr) {
        _root = get_allocator().template new_object<bptree_node_term>();
        static_cast<bptree_node_term *>(_root)->_data.push_back(std::move(data));
        _size = 1;
        return {bptree_iterator(static_cast<bptree_node_term *>(_root), 0), true};
    }

    bptree_node_term *leaf = find_leaf(data.first);

    // проверка дубликата
    for (size_t i = 0; i < leaf->_data.size(); ++i) {
        if (!compare_keys(leaf->_data[i].first, data.first) &&
            !compare_keys(data.first, leaf->_data[i].first)) {
            return {bptree_iterator(leaf, i), false};
        }
    }

    // поиск позиции вставки
    size_t pos = 0;
    while (pos < leaf->_data.size() && compare_keys(leaf->_data[pos].first, data.first)) {
        ++pos;
    }
    leaf->_data.insert(leaf->_data.begin() + pos, std::move(data));
    ++_size;

    // обработка переполнения в стиле B*-дерева
    if (leaf->_data.size() > maximum_keys_in_node) {
        // bstar_overflow_leaf пробует перераспределить ключи с соседом,
        // при неудаче делает тройное расщепление.
        // Возвращает обновлённый узел и новую позицию вставленного элемента.
        auto [new_leaf, new_pos] = bstar_overflow_leaf(leaf, pos);
        return {bptree_iterator(new_leaf, new_pos), true};
    }

    return {bptree_iterator(leaf, pos), true};
}



// Удаление элемента из B*-дерева   O(LogN)



template<typename tkey, typename tvalue, comparator<tkey> compare, std::size_t t>
std::pair<typename BP_tree<tkey, tvalue, compare, t>::bptree_iterator, bool>
BP_tree<tkey, tvalue, compare, t>::erase(const tkey& key) {
    if (_root == nullptr) {
        return {bptree_iterator(nullptr, 0), false};
    }

    bptree_node_term* leaf = find_leaf(key);

    // поиск удаляемого элемента
    size_t pos = 0;
    bool found = false;
    for (; pos < leaf->_data.size(); ++pos) {
        if (!compare_keys(leaf->_data[pos].first, key) &&
            !compare_keys(key, leaf->_data[pos].first)) {
            found = true;
            break;
        }
    }
    if (!found) {
        return {bptree_iterator(nullptr, 0), false};
    }

    // запоминаем итератор на следующий элемент (если он есть)
    bptree_iterator next_iter = get_next_iterator(leaf, pos);

    // флаг: удаляется первый элемент листа
    bool was_first = (pos == 0);

    // удаление
    leaf->_data.erase(leaf->_data.begin() + pos);
    --_size;

    // особый случай корня-листа
    if (leaf == _root) {
        if (leaf->_data.empty()) {
            delete _root;
            _root = nullptr;
        }
        return {next_iter, true};
    }

    // если удалён первый элемент и лист не опустел — обновить разделитель в родителе
    if (was_first && !leaf->_data.empty()) {
        update_parent_separator(leaf, leaf->_data[0].first);
    }

    // обработка недозаполнения (B*-стиль)
    if (leaf->_data.size() < minimum_keys_in_node) {
        // bstar_fix_underflow корректирует итератор, если структура изменилась
        auto [new_leaf, corrected_next_iter] = bstar_fix_underflow(leaf, next_iter);
        return {corrected_next_iter, true};
    }

    return {next_iter, true};
}



// Добавление элемента в B*+-дереве     O(logN)



template <typename TKey, typename TValue, typename Compare, std::size_t Order>
std::pair<typename BSP_tree<TKey, TValue, Compare, Order>::bsptree_iterator, bool> BSP_tree<TKey, TValue, Compare, Order>::insert(const tree_data_type& data)
{
    return emplace(data);
}

template <typename TKey, typename TValue, typename Compare, std::size_t Order>
template <typename ...Args>
std::pair<typename BSP_tree<TKey, TValue, Compare, Order>::bsptree_iterator, bool> BSP_tree<TKey, TValue, Compare, Order>::emplace(Args&&... args)
{
    tree_data_type data(std::forward<Args>(args)...);
    auto existing = find(data.first);
    if (existing != end())
    {
        return { existing, false };
    }
    TKey key = data.first;
    if (_root == nullptr)
    {
        LeafNode* term = make_node_leaf();
        term->data.push_back(std::move(data));
        term->next = nullptr;
        _size++;
        _root = term;
        return { begin(), true };
    }
    insert_bottom_up(_root, std::move(data));
    if (get_keys_size(_root) > maximum_keys_in_root)
    {
        split_root();
    }
    _size++;
    return { find(key), true };
}


template <typename TKey, typename TValue, typename Compare, std::size_t Order>
void BSP_tree<TKey, TValue, Compare, Order>::insert_bottom_up(NodeBase* node, tree_data_type data)
{
    if (node->is_leaf)
    {
        LeafNode* term = static_cast<LeafNode*>(node);
        size_type idx = find_key_index(term, data.first);
        term->data.insert(term->data.begin() + idx, std::move(data));
        return;
    }
    InternalNode* mid = static_cast<InternalNode*>(node);
    size_type i = upper_bound_key_index(mid, data.first);
    insert_bottom_up(mid->children[i], std::move(data));
    if (get_keys_size(mid->children[i]) > maximum_keys_in_node)
    {
        if (!try_lend_key_to_neighbour(mid, i))
            split_child(mid, i);
    }
}



// Удаление элемента в B*+-дереве       O(logN)



template <typename TKey, typename TValue, typename Compare, std::size_t Order>
typename BSP_tree<TKey, TValue, Compare, Order>::bsptree_iterator BSP_tree<TKey, TValue, Compare, Order>::erase(const TKey& key)
{
    if (_root == nullptr)
        return end();
    if (!try_erase_from_node(_root, key))
        return end();
    --_size;
    if (_root->is_leaf)
    {
        LeafNode* root_term = static_cast<LeafNode*>(_root);
        if (root_term->data.empty())
        {
            _root = nullptr;
            delete_node_leaf(root_term);
        }
    }
    else
    {
        InternalNode* root_mid = static_cast<InternalNode*>(_root);
        if (root_mid->keys.empty())
        {
            if (root_mid->children.empty())
            {
                _root = nullptr;
            }
            else
            {
                _root = root_mid->children[0];
            }
            delete_node_internal(root_mid);
        }
    }
    return lower_bound(key);
}




// Выделение памяти в Sorted List   O(N)



[[nodiscard]] void* allocator_sorted_list::do_allocate_sm(size_t size) {

    auto* meta = static_cast<allocator_metadata*>(_trusted_memory);
    std::lock_guard<std::mutex> lock(meta->mtx);

    if (size == 0) {
        return nullptr;
    }

    size_t required = align_size(size) + sizeof(block_header);
    block_header* best = nullptr;

    switch (meta->mode) {
        case fit_mode::first_fit:

            for (auto* b = meta->free_list_head; b; b = b->next) {

                if (b->size >= required) { 
                    best = b; break;
                }
            }  
            break;

        case fit_mode::the_best_fit: {
            
            size_t min = SIZE_MAX;
            for (auto* b = meta->free_list_head; b; b = b->next) {

                if (b->size >= required && b->size < min) { 
                    min = b->size; best = b; 
                }
            }
            break;
        }
        case fit_mode::the_worst_fit: {

            size_t max = 0;
            for (auto* b = meta->free_list_head; b; b = b->next) {

                if (b->size >= required && b->size > max) { 
                    max = b->size; best = b; 
                }
            }
            break;
        }
    }

    if (!best) {
        throw std::bad_alloc();
    }

    size_t remaining = best->size - required;
    remove_from_list(meta->free_list_head, best);

    if (remaining >= sizeof(block_header) + alignof(std::max_align_t)) {
        void* new_addr = reinterpret_cast<char*>(best) + required;
        auto* new_block = block_header::create(new_addr, remaining, true);
        insert_sorted(meta->free_list_head, new_block);
        best->size = required;
    }

    best->is_free = false;
    best->next = best->prev = nullptr;
    return best->data();
}



// Освобождение памяти в Sorted List    O(N)



void allocator_sorted_list::do_deallocate_sm(void* at) {

    if (!at) {
        return;
    }

    auto* block = reinterpret_cast<block_header*>(static_cast<char*>(at) - sizeof(block_header));
    auto* meta = static_cast<allocator_metadata*>(_trusted_memory);
    std::lock_guard<std::mutex> lock(meta->mtx);

    char* mem_start = static_cast<char*>(_trusted_memory);

    if (reinterpret_cast<char*>(block) < mem_start + sizeof(allocator_metadata) ||
        reinterpret_cast<char*>(block) >= mem_start + meta->total_size) {

            return;
    }
        
    bool valid = false;
    block_header* curr = reinterpret_cast<block_header*>(mem_start + sizeof(allocator_metadata));
    block_header* end = reinterpret_cast<block_header*>(mem_start + meta->total_size);
    while (curr < end) {

        if (curr == block && curr->data() == at && !curr->is_free) {
            valid = true;
            break;
        }

        curr = curr->next_physical();
    }
    if (!valid) {
        return;
    }

    block->is_free = true;
    insert_sorted(meta->free_list_head, block);

    auto* right = block->next_physical();

    if (reinterpret_cast<char*>(right) < mem_start + meta->total_size && right->is_free) {

        block->size += right->size;
        remove_from_list(meta->free_list_head, right);
    }

    for (auto* b = meta->free_list_head; b; b = b->next) {

        if (b->next_physical() == block && b->is_free) {
            b->size += block->size;
            remove_from_list(meta->free_list_head, block);
            break;
        }
    }
}


// Выделение памяти в Boundary Tags     O(N)


void* allocator_boundary_tags::do_allocate_sm(size_t size) {
    auto* m = meta(_trusted_memory);
    std::lock_guard<std::mutex> lock(m->mtx);

    size_t required_total = size + META_SIZE;
    void* chosen = nullptr;
    void* curr = m->free_list_head;
    auto mode = m->mode;

    if (mode == allocator_with_fit_mode::fit_mode::first_fit) {
        while (curr) {
            if (block_size(curr) >= required_total) {
                chosen = curr;
                break;
            }
            curr = footer_next_free_ref(curr);
        }
    } else if (mode == allocator_with_fit_mode::fit_mode::the_best_fit) {
        size_t best = SIZE_MAX;
        while (curr) {
            size_t sz = block_size(curr);
            if (sz >= required_total && sz < best) {
                best = sz;
                chosen = curr;
            }
            curr = footer_next_free_ref(curr);
        }
    } else {
        size_t worst = 0;
        while (curr) {
            size_t sz = block_size(curr);
            if (sz >= required_total && sz > worst) {
                worst = sz;
                chosen = curr;
            }
            curr = footer_next_free_ref(curr);
        }
    }

    if (!chosen) {
        throw std::bad_alloc();
    }

    remove_from_free_list(m, chosen);

    size_t total = block_size(chosen);
    void* old_prev = footer_prev_ref(chosen);
    void* old_next = footer_next_ref(chosen);

    if (total >= required_total + META_SIZE) {
        char* base = static_cast<char*>(chosen) - HEADER_SIZE;
        char* rem_base = base + required_total;
        void* remainder_user = rem_base + HEADER_SIZE;
        size_t remainder_total = total - required_total;

        set_header(chosen, required_total, true);
        set_footer_links(chosen, required_total, old_prev, remainder_user);

        set_header(remainder_user, remainder_total, false);
        set_footer_links(remainder_user, remainder_total, chosen, old_next);
        footer_next_free_ref(remainder_user) = nullptr;

        if (old_prev) {
            footer_next_ref(old_prev) = chosen;
        }
        if (old_next) {
            footer_prev_ref(old_next) = remainder_user;
        }

        insert_free_list(m, remainder_user);
    } else {
        set_header(chosen, total, true);
    }

    return chosen;
}



// Освобождение памяти в Boundary Tags      O(1)



void allocator_boundary_tags::do_deallocate_sm(void* at) {
    auto* m = meta(_trusted_memory);
    std::lock_guard<std::mutex> lock(m->mtx);

    char* area_start = block_area(_trusted_memory);
    char* mem_start = area_start + HEADER_SIZE;
    char* mem_end   = area_start + m->total_space_size;

    if (at < mem_start || at >= mem_end) {
        throw std::logic_error("allocator_boundary_tags: pointer does not belong to this allocator");
    }

    if (!is_occupied(at)) {
        throw std::logic_error("allocator_boundary_tags: double free or not an allocated block");
    }

    verify_block_links(at, m);

    void* curr = at;
    size_t total = block_size(curr);
    set_header(curr, total, false);

    void* next = footer_next_ref(curr);
    if (next && !is_occupied(next)) {

        verify_block_links(next, m);
        size_t next_total = block_size(next);
        void* next_next = footer_next_ref(next);
        void* curr_prev = footer_prev_ref(curr);
        remove_from_free_list(m, next);
        total += next_total;
        set_header(curr, total, false);
        set_footer_links(curr, total, curr_prev, next_next);

        if (next_next) {
            footer_prev_ref(next_next) = curr;
        }
    }

    void* prev = footer_prev_ref(curr);
    if (prev && !is_occupied(prev)) {

        verify_block_links(prev, m);
        size_t prev_total = block_size(prev);
        void* prev_prev = footer_prev_ref(prev);
        void* curr_next = footer_next_ref(curr);
        remove_from_free_list(m, prev);
        size_t new_total = prev_total + total;
        curr = prev;
        set_header(curr, new_total, false);
        set_footer_links(curr, new_total, prev_prev, curr_next);

        if (prev_prev) {
            footer_next_ref(prev_prev) = curr;
        }
        if (curr_next) {
            footer_prev_ref(curr_next) = curr;
        }
    }

    insert_free_list(m, curr);
}



// Выделение памяти в Buddies System        O(logM) (M - максимальный размер блока)



[[nodiscard]] void *allocator_buddies_system::do_allocate_sm(
    size_t size)
{
    auto* meta = get_meta(_trusted_memory);
    std::lock_guard<std::mutex> lock(meta->sync_mutex);
    size_t required_with_meta = size + occupied_block_metadata_size;
    unsigned char required_k = get_k_for_size(required_with_meta, meta->max_k);
    if (required_k > meta->max_k) {
        return nullptr;
    }
    unsigned char best_k = required_k;
    void* best_block = nullptr;
    void* best_prev = nullptr;
    if (meta->fit_mode == allocator_with_fit_mode::fit_mode::first_fit) {
        for (unsigned char k = required_k; k <= meta->max_k && !best_block; k++) {
            best_block = get_free_list(_trusted_memory, k);
            if (best_block) {
                best_k = k;
                break;
            }
        }
    } else if (meta->fit_mode == allocator_with_fit_mode::fit_mode::the_best_fit) {
        for (unsigned char k = required_k; k <= meta->max_k && !best_block; k++) {
            void* block = get_free_list(_trusted_memory, k);
            if (block) {
                best_block = block;
                best_k = k;
                break;
            }
        }
    } else if (meta->fit_mode == allocator_with_fit_mode::fit_mode::the_worst_fit) {
        for (int k = meta->max_k; k >= required_k; k--) {
            size_t levels_count = meta->max_k - min_k + 1;
            void* pool_start = static_cast<char*>(_trusted_memory) + allocator_metadata_size + sizeof(void*) * levels_count;
            void* pool_end = static_cast<char*>(pool_start) + (static_cast<size_t>(1) << meta->max_k);
            if (k < min_k) break;
            void* block = get_free_list(_trusted_memory, k);
            if (block) {
                if (block >= pool_start && block < pool_end) {
                    best_block = block;
                    best_k = (unsigned char)k;
                    break;
                }
            }
        }
    }
    if (!best_block) {
        return nullptr;
    }
    size_t levels_count = meta->max_k - min_k + 1;
    void* first_block_addr = static_cast<char*>(_trusted_memory) + allocator_metadata_size + sizeof(void*) * levels_count;
    void* prev = find_prev_in_free_list(_trusted_memory, best_block);
    remove_from_free_list(_trusted_memory, best_block, prev);
    void* current = best_block;
    unsigned char current_k = best_k;
    while (current_k > required_k) {
        --current_k;
        size_t half_size = block_size_from_k(current_k);
        void* buddy = get_buddy(current, half_size, first_block_addr);
        set_block_metadata(buddy, false, current_k);
        insert_into_free_list(_trusted_memory, buddy);
        set_block_metadata(current, false, current_k);
    }
    set_block_metadata(current, true, current_k);
    return get_user_ptr(current);
}



// Освобождение памяти в Buddies System         O(logM) (M - максимальный размер блока)



void allocator_buddies_system::do_deallocate_sm(void *at)
{
    if (!at) {
        return;
    }
    auto* meta = get_meta(_trusted_memory);
    std::lock_guard<std::mutex> lock(meta->sync_mutex);
    size_t levels_count = meta->max_k - min_k + 1;
    void* first_block_addr = static_cast<char*>(_trusted_memory) + allocator_metadata_size + sizeof(void*) * levels_count;
    size_t pool_size = static_cast<size_t>(1) << meta->max_k;
    void* storage_end = static_cast<char*>(first_block_addr) + pool_size;
    void* block = get_block_ptr(at);
    if (block < first_block_addr || block >= storage_end) {
        return;
    }
    unsigned char k = get_block_k(block);
    set_block_metadata(block, false, k);
    void* current = block;
    unsigned char current_k = k;
    while (current_k < meta->max_k) {
        size_t block_size = block_size_from_k(current_k);
        void* buddy = get_buddy(current, block_size, first_block_addr);
        void* pool_end = static_cast<char*>(first_block_addr) + (static_cast<size_t>(1) << meta->max_k);
        if (buddy < first_block_addr || buddy >= pool_end) {
            break;
        }
        unsigned char buddy_k = get_block_k(buddy);
        if (!is_block_occupied(buddy) && buddy_k == current_k) {
            void* prev = find_prev_in_free_list(_trusted_memory, buddy);
            bool buddy_is_in_list = (prev != nullptr) || (get_free_list(_trusted_memory, current_k) == buddy);
            if (buddy_is_in_list) {
                remove_from_free_list(_trusted_memory, buddy, prev);
                if (buddy < current) {
                    current = buddy;
                }
                current_k++;
                set_block_metadata(current, false, current_k);
            } else {
                break;
            }
        } else {
            break;
        }
    }
    insert_into_free_list(_trusted_memory, current);
}



// Выделение памяти в Allocator Red Black Tree      O(logN)



[[nodiscard]] void *allocator_red_black_tree::do_allocate_sm(
    size_t size)
{
    auto* meta = get_meta(_trusted_memory);
    std::lock_guard<std::mutex> lock(meta->sync_mutex);
    void* block = nullptr;
    switch (meta->fit_mode) {
        case (allocator_with_fit_mode::fit_mode::first_fit):
            block = rb_find_first_fit(meta->root, size);
            break;
        case (allocator_with_fit_mode::fit_mode::the_best_fit):
            block = rb_find_best_fit(meta->root, size);
            break;
        case (allocator_with_fit_mode::fit_mode::the_worst_fit):
            block = rb_find_worst_fit(meta->root, size);
            break;
    }
    if (!block) {
        return nullptr;
    }

    rb_delete(meta->root, block);
    size_t block_size = get_block_size(block);
    size_t remaining = block_size - size;
    if (remaining >= free_block_metadata_size) {
        void* new_block = static_cast<char*>(block) + size + free_block_metadata_size;
        block_data* new_data = get_block_data(new_block);
        new_data->occupied = false;
        new_data->color = block_color::RED;
        get_block_size(new_block) = remaining - free_block_metadata_size;
        get_block_parent(new_block) = nullptr;
        get_block_left(new_block) = nullptr;
        get_block_right(new_block) = nullptr;
        get_block_next(new_block) = get_block_next(block);
        if (get_block_next(block)) {
            get_block_prev(get_block_next(block)) = new_block;
        }
        get_block_prev(new_block) = block;
        get_block_next(block) = new_block;
        rb_insert(meta->root, new_block, get_block_size(new_block));
        get_block_size(block) = size;
    }
    block_data* data = get_block_data(block);
    data->occupied = true;
    return static_cast<char*>(block) + free_block_metadata_size;
}




// Освобождение памяти в Allocator Red Black Tree       O(logN)



void allocator_red_black_tree::do_deallocate_sm(
    void *at)
{
    if (!at) {
        return;
    }
    auto* meta = get_meta(_trusted_memory);
    std::lock_guard<std::mutex> lock(meta->sync_mutex);
    void* block = static_cast<char*>(at) - free_block_metadata_size;
    if (block < meta->first_block || block >= static_cast<char*>(_trusted_memory) + meta->total_size) {
        return;
    }
    block_data* data = get_block_data(block);
    data->occupied = false;
    if (get_block_next(block) && !is_block_occupied(get_block_next(block))) {
        void* next = get_block_next(block);
        rb_delete(meta->root, next);
        get_block_size(block) += get_block_size(next) + free_block_metadata_size;
        get_block_next(block) = get_block_next(next);
        if (get_block_next(block)) {
            get_block_prev(get_block_next(block)) = block;
        }
    }

    if (get_block_prev(block) && !is_block_occupied(get_block_prev(block))) {
        void* prev = get_block_prev(block);
        rb_delete(meta->root, prev);
        get_block_size(prev) += get_block_size(block) + free_block_metadata_size;
        get_block_next(prev) = get_block_next(block);
        if (get_block_next(block)) {
            get_block_prev(get_block_next(block)) = prev;
        }
        block = prev;
    }
    rb_insert(meta->root, block, get_block_size(block));
}