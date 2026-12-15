Sparse List
===========
[Home](../Documentation.md)

Header: ```<Modeling/SparseList.h>```

A Sparse List is a contiguos list of elements that can be invalid.

```c++
template <typename T, bool UseFreeList = true>
class SparseList
{
public:
    using Type = T;

    SparseList() = default;
    SparseList(const SparseList& Other) = delete;
    SparseList(SparseList&& Other) noexcept = delete;
    SparseList& operator=(const SparseList& Other) = delete;
    SparseList& operator=(SparseList&& Other) noexcept = delete;
    ~SparseList();
    
    // Reserving memory space in the array
    void Reserve(size_t Size);

    // Resize the list to a given size with all new element added initialized to a default value
    void Resize(size_t Size) requires (std::is_default_constructible_v<T>);
    void Resize(size_t Size) requires (!std::is_default_constructible_v<T>) = delete;
    
    // Add an element by looking for a free spot in the array, if none is found, add it to the end
    size_t AddEmplace() requires (std::is_default_constructible_v<T>);
    size_t AddEmplace() requires (!std::is_default_constructible_v<T>) = delete;
    size_t AddEmplace(T&& Value);
    template <typename ...Args>
    size_t AddEmplace(Args&&... Params);
    
    // Add an element to the back of the array, ignoring any free spot before.
    void EmplaceBack() requires (std::is_default_constructible_v<T>);
    void EmplaceBack() requires (!std::is_default_constructible_v<T>) = delete;
    void EmplaceBack(T&& Value);
    template <typename ...Args>
    void EmplaceBack(Args&&... Params);
    
    // Invalidate an element at a given index
    void RemoveAt(size_t Index);
    
    // Invalate every elments in the list
    void Clear();

    // Release memory that is not used in the array from the end of said array
    void ShrinkToFit();
    
    bool IsValid(size_t Index) const;
    T& operator[](size_t Index);
    const T& operator[](size_t Index) const;
    T* At(size_t Index);
    const T* At(size_t Index) const;
    
    size_t Size() const;
    size_t Capacity() const;
    
    std::span<const T> Data() const;
    std::span<T> Data();
    INLINE const std::vector<bool>& Validity() const {return m_Validity;}
    
    void Swap(size_t Index1, size_t Index2);
    
private:
    struct MemType {uint8_t cell[sizeof(T)];};
    
    std::vector<MemType> m_Data;
    std::vector<bool> m_Validity;
    std::stack<size_t> m_FreeList;
    size_t m_FreeCount = 0;
};
```

