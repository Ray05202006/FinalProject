#include "vector.h"

vector initVector() {
    vector vec;
    vec.SIZE = 0;
    memset(vec.array, 0, sizeof(vec.array));
    return vec;
}

void pushbackVector(vector* vec, int32_t val) {
    if (vec == NULL || vec->SIZE >= 256) {
        return; // 檢查是否為空指針或已達到最大容量
    }
    
    vec->SIZE++;
    vec->array[vec->SIZE] = val;
}

void popbackVector(vector* vec) {
    if (vec == NULL || vec->SIZE == 0) {
        return; // 檢查是否為空指針或向量為空
    }
    
    vec->SIZE--;
}

//刪除第一個元素並返回其值
int32_t popup_vector(vector* vec) {
    if (vec == NULL || vec->SIZE == 0) {
        return -1; // 檢查是否為空指針或向量為空，返回-1表示錯誤
    }
    
    int32_t value = vec->array[1];
    eraseVector(vec, 1); // 刪除第一個元素
    vec->SIZE--;
    return value;
}

void clearVector(vector* vec) {
    if (vec == NULL) {
        return; // 檢查是否為空指針
    }
    
    vec->SIZE = 0;
}

void eraseVector(vector* vec, int index) {
    if (vec == NULL || index < 0 || index >= vec->SIZE) {
        return; // 檢查是否為空指針或索引無效
    }
    
    // 將索引後的所有元素向前移動一位
    for (int i = index; i < vec->SIZE; i++) {
        vec->array[i] = vec->array[i + 1];
    }
    
    vec->SIZE--;
}