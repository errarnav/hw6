#ifndef HT_H
#define HT_H

#include <vector>
#include <iostream>
#include <cmath>
#include <stdexcept>
#include <functional>
#include <utility>

typedef size_t HASH_INDEX_T;


// Complete - Base Prober class
template <typename KeyType>
struct Prober {
    // Data members
    HASH_INDEX_T start_;    // initial hash location, h(k)
    HASH_INDEX_T m_;        // table size
    size_t numProbes_;      // probe attempts for statistic tracking
    static const HASH_INDEX_T npos = (HASH_INDEX_T)-1; // used to indicate probing failed
    void init(HASH_INDEX_T start, HASH_INDEX_T m, const KeyType& key)
    {
        (void) key;  // avoid unused argument warnings since base class doesn't use key
        start_ = start;
        m_ = m;
        numProbes_ = 0;
    }
    HASH_INDEX_T next() {
        throw std::logic_error("Not implemented...should use derived class");
    }
};

// Almost Complete - Fill in the if statement below.
template <typename KeyType>
struct LinearProber : public Prober<KeyType> {

    HASH_INDEX_T next()
    {
        // Failure after m probes (we tried every slot)
        if(this->numProbes_ >= this->m_) {
            return this->npos;
        }
        HASH_INDEX_T loc = (this->start_ + this->numProbes_) % this->m_;
        this->numProbes_++;
        return loc;
    }
};

// To be completed
template <typename KeyType, typename Hash2>
struct DoubleHashProber : public Prober<KeyType>
{
    Hash2 h2_;              /// h2(k)
    HASH_INDEX_T dhstep_;   /// Stepsize to use for double hash probing

    /// Moduli to use for double hashing as table increases (resizes)
    static const HASH_INDEX_T DOUBLE_HASH_MOD_VALUES[];
    /// The number of elements in the array above
    static const int DOUBLE_HASH_MOD_SIZE;

    //==================================
    // Add data members, as desired
    //==================================

private:
    HASH_INDEX_T findModulusToUseFromTableSize(HASH_INDEX_T currTableSize)
    {
        HASH_INDEX_T modulus = DOUBLE_HASH_MOD_VALUES[0];
        // find the modulus that is just smaller than the table size
        for(int i=0; i < DOUBLE_HASH_MOD_SIZE && DOUBLE_HASH_MOD_VALUES[i] < currTableSize; i++)
        {
            modulus = DOUBLE_HASH_MOD_VALUES[i];
        }
        return modulus;
    }

public:
    /**
     * @brief Construct a new Double Hash Prober
     *     Accepts information that must be provided outside the hash table
     *      (i.e. apart from internal hash table info/parameters)
     *
     * @param h2  h2(k) - Object with an operator()(const KeyType&) defined for it
     */
    DoubleHashProber(const Hash2& h2 = Hash2()) : h2_(h2), dhstep_(1) {}

    /**
     * @brief Supplies info the hash table must provide
     *
     * @param start Starting location for probing (i.e. h1(k))
     * @param m     Table size
     * @param key   Key (in case further hashing is necessary)
     */
    void init(HASH_INDEX_T start, HASH_INDEX_T m, const KeyType& key)
    {
        Prober<KeyType>::init(start, m, key);
        HASH_INDEX_T modulus = findModulusToUseFromTableSize(m);
        // Compute probe stepsize given modulus and h2(k)
        // step = m2 - (h2(k) % m2)
        dhstep_ = modulus - (h2_(key) % modulus);
        if(dhstep_ == 0) dhstep_ = 1; // safety (shouldn't happen with modulus prime, but humans exist)
    }

    HASH_INDEX_T next()
    {
        // Failure after m probes (we tried every slot)
        if(this->numProbes_ >= this->m_) {
            return this->npos;
        }
        // loc_i = (start + i*step) % m
        HASH_INDEX_T loc = (this->start_ + (this->numProbes_ * dhstep_) % this->m_) % this->m_;
        this->numProbes_++;
        return loc;
    }
};

// Initialization of static array (do not alter)
template <typename KeyType, typename Hash2>
const HASH_INDEX_T DoubleHashProber<KeyType, Hash2>::DOUBLE_HASH_MOD_VALUES[] =
{
    7, 19, 43, 89, 193, 389, 787, 1583, 3191, 6397, 12841, 25703, 51431, 102871,
    205721, 411503, 823051, 1646221, 3292463, 6584957, 13169963, 26339921, 52679927,
    105359939, 210719881, 421439749, 842879563, 1685759113
};

// Initialization of static array size (do not alter)
template <typename KeyType, typename Hash2>
const int DoubleHashProber<KeyType, Hash2>::DOUBLE_HASH_MOD_SIZE =
    sizeof(DoubleHashProber<KeyType, Hash2>::DOUBLE_HASH_MOD_VALUES)/sizeof(HASH_INDEX_T);

// Hash Table Interface
template<
    typename K,
    typename V,
    typename Prober = LinearProber<K>,
    typename Hash = std::hash<K>,
    typename KEqual = std::equal_to<K> >
class HashTable
{
public:
    typedef K KeyType;
    typedef V ValueType;
    typedef std::pair<KeyType, ValueType> ItemType;
    typedef Hash Hasher;
    struct HashItem {
        ItemType item;
        bool deleted;
        HashItem(const ItemType& newItem){
            item = newItem;
            deleted = false;
        }
    };

    HashTable(
        double resizeAlpha = 0.4,
        const Prober& prober = Prober(),
        const Hasher& hash = Hasher(),
        const KEqual& kequal = KEqual());

    ~HashTable();

    bool empty() const;
    size_t size() const;

    void insert(const ItemType& p);
    void remove(const KeyType& key);

    ItemType const * find(const KeyType& key) const;
    ItemType * find(const KeyType& key);

    const ValueType& at(const KeyType& key) const;
    ValueType& at(const KeyType& key);
    const ValueType& operator[](const KeyType& key) const;
    ValueType& operator[](const KeyType& key);

    void reportAll(std::ostream& out) const;
    void clearTotalProbes() { totalProbes_ = 0; }
    size_t totalProbes() const { return totalProbes_; }

private:
    HashItem * internalFind(const KeyType& key) const;
    HASH_INDEX_T probe(const KeyType& key) const;

    static const HASH_INDEX_T npos = Prober::npos;

    void resize();

    std::vector<HashItem*> table_;
    Hasher hash_;
    KEqual kequal_;
    mutable Prober prober_;
    mutable size_t totalProbes_;
    static const HASH_INDEX_T CAPACITIES[];
    HASH_INDEX_T mIndex_;

    // Additional data members needed
    double resizeAlpha_;
    size_t numItems_;    // count of occupied buckets INCLUDING deleted (tombstones)
    size_t numDeleted_;  // number of deleted tombstones (subset of numItems_)
};

// ----------------------------------------------------------------------------
//                           Hash Table Implementation
// ----------------------------------------------------------------------------

// Static array of prime table sizes
template<typename K, typename V, typename Prober, typename Hash, typename KEqual>
const HASH_INDEX_T HashTable<K,V,Prober,Hash,KEqual>::CAPACITIES[] =
    {
        11, 23, 47, 97, 197, 397, 797, 1597, 3203, 6421, 12853, 25717, 51437, 102877,
        205759, 411527, 823117, 1646237, 3292489, 6584983, 13169977, 26339969, 52679969,
        105359969, 210719881, 421439783, 842879579, 1685759167
    };

template<typename K, typename V, typename Prober, typename Hash, typename KEqual>
HashTable<K,V,Prober,Hash,KEqual>::HashTable(
    double resizeAlpha, const Prober& prober, const Hasher& hash, const KEqual& kequal)
    : table_(),
      hash_(hash),
      kequal_(kequal),
      prober_(prober),
      totalProbes_(0),
      mIndex_(0),
      resizeAlpha_(resizeAlpha),
      numItems_(0),
      numDeleted_(0)
{
    if(resizeAlpha_ <= 0.0 || resizeAlpha_ > 1.0) {
        throw std::invalid_argument("resizeAlpha must be in (0, 1].");
    }
    table_.assign(CAPACITIES[mIndex_], nullptr);
}

template<typename K, typename V, typename Prober, typename Hash, typename KEqual>
HashTable<K,V,Prober,Hash,KEqual>::~HashTable()
{
    for(HASH_INDEX_T i = 0; i < CAPACITIES[mIndex_]; ++i) {
        delete table_[i];
        table_[i] = nullptr;
    }
}

template<typename K, typename V, typename Prober, typename Hash, typename KEqual>
bool HashTable<K,V,Prober,Hash,KEqual>::empty() const
{
    return (numItems_ - numDeleted_) == 0;
}

template<typename K, typename V, typename Prober, typename Hash, typename KEqual>
size_t HashTable<K,V,Prober,Hash,KEqual>::size() const
{
    return numItems_ - numDeleted_;
}

template<typename K, typename V, typename Prober, typename Hash, typename KEqual>
void HashTable<K,V,Prober,Hash,KEqual>::insert(const ItemType& p)
{
    // Resize BEFORE inserting a new element if load factor >= alpha
    double load = static_cast<double>(numItems_) / static_cast<double>(CAPACITIES[mIndex_]);
    if(load >= resizeAlpha_) {
        resize();
    }

    HASH_INDEX_T loc = probe(p.first);
    if(loc == npos) {
        throw std::logic_error("No free location available for insert");
    }

    // If empty bucket: insert new
    if(table_[loc] == nullptr) {
        table_[loc] = new HashItem(p);
        numItems_++;
        return;
    }

    // Otherwise probe() only returns a filled bucket if it's the (non-deleted) key
    // Update its value
    table_[loc]->item.second = p.second;
}

template<typename K, typename V, typename Prober, typename Hash, typename KEqual>
void HashTable<K,V,Prober,Hash,KEqual>::remove(const KeyType& key)
{
    HashItem* item = internalFind(key);
    if(item == nullptr) return;
    if(!item->deleted) {
        item->deleted = true;
        numDeleted_++;
    }
}

template<typename K, typename V, typename Prober, typename Hash, typename KEqual>
typename HashTable<K,V,Prober,Hash,KEqual>::ItemType const * HashTable<K,V,Prober,Hash,KEqual>::find(const KeyType& key) const
{
    HASH_INDEX_T h = this->probe(key);
    if((npos == h) || nullptr == table_[h] ){
        return nullptr;
    }
    return &table_[h]->item;
}

template<typename K, typename V, typename Prober, typename Hash, typename KEqual>
typename HashTable<K,V,Prober,Hash,KEqual>::ItemType * HashTable<K,V,Prober,Hash,KEqual>::find(const KeyType& key)
{
    HASH_INDEX_T h = this->probe(key);
    if((npos == h) || nullptr == table_[h] ){
        return nullptr;
    }
    return &table_[h]->item;
}

template<typename K, typename V, typename Prober, typename Hash, typename KEqual>
const typename HashTable<K,V,Prober,Hash,KEqual>::ValueType& HashTable<K,V,Prober,Hash,KEqual>::at(const KeyType& key) const
{
    HashItem const * item = this->internalFind(key);
    if(item == nullptr) { throw std::out_of_range("Bad key"); }
    return item->item.second;
}

template<typename K, typename V, typename Prober, typename Hash, typename KEqual>
typename HashTable<K,V,Prober,Hash,KEqual>::ValueType& HashTable<K,V,Prober,Hash,KEqual>::at(const KeyType& key)
{
    HashItem * item = this->internalFind(key);
    if(item == nullptr) { throw std::out_of_range("Bad key"); }
    return item->item.second;
}

template<typename K, typename V, typename Prober, typename Hash, typename KEqual>
const typename HashTable<K,V,Prober,Hash,KEqual>::ValueType& HashTable<K,V,Prober,Hash,KEqual>::operator[](const KeyType& key) const
{
    return this->at(key);
}

template<typename K, typename V, typename Prober, typename Hash, typename KEqual>
typename HashTable<K,V,Prober,Hash,KEqual>::ValueType& HashTable<K,V,Prober,Hash,KEqual>::operator[](const KeyType& key)
{
    return this->at(key);
}

template<typename K, typename V, typename Prober, typename Hash, typename KEqual>
typename HashTable<K,V,Prober,Hash,KEqual>::HashItem* HashTable<K,V,Prober,Hash,KEqual>::internalFind(const KeyType& key) const
{
    HASH_INDEX_T h = this->probe(key);
    if((npos == h) || nullptr == table_[h] ){
        return nullptr;
    }
    return table_[h];
}

template<typename K, typename V, typename Prober, typename Hash, typename KEqual>
void HashTable<K,V,Prober,Hash,KEqual>::resize()
{
    // Move to next capacity
    // (array length known via sizeof trick)
    const int CAP_SIZE = sizeof(CAPACITIES) / sizeof(HASH_INDEX_T);
    if(mIndex_ + 1 >= static_cast<HASH_INDEX_T>(CAP_SIZE)) {
        throw std::logic_error("No more capacities available for resize()");
    }

    HASH_INDEX_T oldCap = CAPACITIES[mIndex_];
    std::vector<HashItem*> oldTable = std::move(table_);

    mIndex_++;
    HASH_INDEX_T newCap = CAPACITIES[mIndex_];
    table_.assign(newCap, nullptr);

    // Reset counts (deleted items are removed permanently during resize)
    numItems_ = 0;
    numDeleted_ = 0;

    // Rehash only non-deleted items; free deleted items too
    for(HASH_INDEX_T i = 0; i < oldCap; ++i)
    {
        HashItem* ptr = oldTable[i];
        if(ptr == nullptr) continue;

        if(ptr->deleted) {
            delete ptr;
            continue;
        }

        // Reinsert into new table without triggering resize()
        HASH_INDEX_T h = hash_(ptr->item.first) % newCap;
        prober_.init(h, newCap, ptr->item.first);

        HASH_INDEX_T loc = prober_.next();
        while(Prober::npos != loc)
        {
            if(table_[loc] == nullptr) {
                table_[loc] = new HashItem(ptr->item);
                numItems_++;
                break;
            }
            loc = prober_.next();
        }
        delete ptr;

        if(loc == Prober::npos) {
            throw std::logic_error("Rehash failed during resize (should not happen)");
        }
    }
}

template<typename K, typename V, typename Prober, typename Hash, typename KEqual>
HASH_INDEX_T HashTable<K,V,Prober,Hash,KEqual>::probe(const KeyType& key) const
{
    HASH_INDEX_T h = hash_(key) % CAPACITIES[mIndex_];
    prober_.init(h, CAPACITIES[mIndex_], key);

    HASH_INDEX_T loc = prober_.next();
    totalProbes_++;
    while(Prober::npos != loc)
    {
        if(nullptr == table_[loc] ) {
            return loc;
        }
        // Return loc if the key exists here AND is not deleted
        else if(!table_[loc]->deleted && kequal_(table_[loc]->item.first, key)) {
            return loc;
        }
        loc = prober_.next();
        totalProbes_++;
    }

    return npos;
}

template<typename K, typename V, typename Prober, typename Hash, typename KEqual>
void HashTable<K, V, Prober, Hash, KEqual>::reportAll(std::ostream& out) const
{
    for(HASH_INDEX_T i = 0; i < CAPACITIES[mIndex_]; ++i)
    {
        if(table_[i] != nullptr)
        {
            out << "Bucket " << i << ": " << table_[i]->item.first << " " << table_[i]->item.second;
            if(table_[i]->deleted) out << " (deleted)";
            out << std::endl;
        }
    }
}

#endif