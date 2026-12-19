#ifndef SORT_H
#define SORT_H

#include <utility>

constexpr int kInsertionCutoff = 10;

template <typename T>
void move_swap(T& a, T& b) {
    if (&a == &b) {
        return;
    }
    T temporary = std::move(a);
    a = std::move(b);
    b = std::move(temporary);
}

template <typename T, typename Compare>
void insertion_sort(T* first, T* last, Compare comp) {
    if (first == last) {
        return;
    }
    for (T* i = first + 1; i < last; ++i) {
        T current = std::move(*i);
        T* j = i;
        while (j > first && comp(current, *(j - 1))) {
            *j = std::move(*(j - 1));
            --j;
        }
        *j = std::move(current);
    }
}

template <typename T, typename Compare>
T* partition(T* first, T* last, Compare comp) {
    T* hi = last - 1;
    T* mid = first + (last - first) / 2;

    if (comp(*mid, *first)) {
        move_swap(*first, *mid);
    }
    if (comp(*hi, *mid)) {
        move_swap(*mid, *hi);
    }
    if (comp(*mid, *first)) {
        move_swap(*first, *mid);
    }
    move_swap(*first, *mid);

    T pivot = *first;
    T* i = first;
    T* j = last;
    for (;;) {
        while (comp(*++i, pivot)) {
            if (i == hi) {
                break;
            }
        }
        while (comp(pivot, *--j)) {
            if (j == first) {
                break;
            }
        }
        if (i >= j) {
            break;
        }
        move_swap(*i, *j);
    }
    move_swap(*first, *j);
    return j;
}

template <typename T, typename Compare>
void sort(T* first, T* last, Compare comp, int cutoff = kInsertionCutoff) {
    if (first == last) {
        return;
    }
    while (last - first > cutoff) {
        T* pivot = partition(first, last, comp);
        if (pivot - first < last - (pivot + 1)) {
            sort(first, pivot, comp, cutoff);
            first = pivot + 1;
        } else {
            sort(pivot + 1, last, comp, cutoff);
            last = pivot;
        }
    }
    insertion_sort(first, last, comp);
}

#endif
