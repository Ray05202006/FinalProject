#include "vector.h"

vector initVector() {
    vector vec;
    vec.SIZE = 0;
    memset(vec.array, 0, sizeof(vec.array));
    return vec;
}

void pushbackVector(vector* vec, int32_t val) {
    if (vec == NULL || vec->SIZE >= 255) {
        printf("[VECTOR DEBUG] pushbackVector: failed - vec is NULL or SIZE >= 255 (SIZE=%d)\n", vec ? vec->SIZE : -1);
        return; // 檢查是否為空指針或已達到最大容量 (255 because we use 1-based indexing)
    }
    
    if (val == 0) {
        printf("[VECTOR DEBUG] pushbackVector: WARNING - Adding ID 0 to vector\n");
    }
    
    vec->SIZE++;
    vec->array[vec->SIZE] = val; // 1-based: store at position SIZE (which is now incremented)
    printf("[VECTOR DEBUG] pushbackVector: added value %d at position %d, new size: %d\n", val, vec->SIZE, vec->SIZE);
}

void popbackVector(vector* vec) {
    if (vec == NULL || vec->SIZE == 0) {
        return; // 檢查是否為空指針或向量為空
    }
    
    vec->SIZE--; // 1-based: just decrement SIZE, last element at array[SIZE+1] becomes inaccessible
}

//刪除第一個元素並返回其值
int32_t popup_vector(vector* vec) {
    if (vec == NULL || vec->SIZE == 0) {
        printf("[VECTOR DEBUG] popup_vector: vector is NULL or empty (SIZE=%d)\n", vec ? vec->SIZE : -1);
        return -1; // 檢查是否為空指針或向量為空，返回-1表示錯誤
    }
    
    int32_t value = vec->array[1]; // 1-based: first element is at index 1
    printf("[VECTOR DEBUG] popup_vector: retrieving value %d from position 1, vector size before erase: %d\n", value, vec->SIZE);
    eraseVector(vec, 1); // 刪除第一個元素 (1-based index)
    printf("[VECTOR DEBUG] popup_vector: after erase, vector size: %d\n", vec->SIZE);
    return value;
}

void clearVector(vector* vec) {
    if (vec == NULL) {
        return; // 檢查是否為空指針
    }
    
    vec->SIZE = 0;
}

void eraseVector(vector* vec, int index) {
    if (vec == NULL || index < 1 || index > vec->SIZE) {
        return; // 檢查是否為空指針或索引無效 (1-based: valid range is 1 to SIZE)
    }
    
    // 將索引後的所有元素向前移動一位
    for (int i = index; i < vec->SIZE; i++) {
        vec->array[i] = vec->array[i + 1];
    }
    
    vec->SIZE--;
}