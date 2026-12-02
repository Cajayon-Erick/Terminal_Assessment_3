#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <queue>
#include <algorithm>
#include <sstream>
#include <limits>
#include <cctype>
#include <iomanip>

using namespace std;

// ParkMaint - Park Equipment Maintenance
// Single-file C++17 version based on the Group 07 TA3 Manual and Worksheet.
// Structures: BST, separate-chaining hash table, array-based binary heap,
// graph adjacency list + BFS, and merge sort.

struct Asset {
    int id;
    string name;
    char location;
    string status;
};

struct ServiceRequest {
    string id;
    int assetId;
    int urgency;
    int arrival;
};

// ------------------------- Binary Search Tree -------------------------
class AssetBST {
private:
    struct Node {
        Asset* asset;
        Node* left;
        Node* right;
        explicit Node(Asset* a) : asset(a), left(nullptr), right(nullptr) {}
    };
    Node* root;

    void destroyIteratively(Node* node) {
        if (!node) return;
        vector<Node*> nodes;
        nodes.push_back(node);
        while (!nodes.empty()) {
            Node* current = nodes.back();
            nodes.pop_back();
            if (current->left) nodes.push_back(current->left);
            if (current->right) nodes.push_back(current->right);
            delete current;
        }
    }

public:
    AssetBST() : root(nullptr) {}
    ~AssetBST() { destroyIteratively(root); }
    AssetBST(const AssetBST&) = delete;
    AssetBST& operator=(const AssetBST&) = delete;

    bool insert(Asset* asset) {
        Node** current = &root;
        while (*current) {
            if (asset->id == (*current)->asset->id) return false;
            if (asset->id < (*current)->asset->id) current = &((*current)->left);
            else current = &((*current)->right);
        }
        *current = new Node(asset);
        return true;
    }

    Asset* find(int id, int& comparisons) const {
        comparisons = 0;
        Node* current = root;
        while (current) {
            ++comparisons;
            if (id == current->asset->id) return current->asset;
            current = (id < current->asset->id) ? current->left : current->right;
        }
        return nullptr;
    }

    vector<Asset*> inOrder() const {
        vector<Asset*> result;
        vector<Node*> stack;
        Node* current = root;
        while (current || !stack.empty()) {
            while (current) {
                stack.push_back(current);
                current = current->left;
            }
            current = stack.back();
            stack.pop_back();
            result.push_back(current->asset);
            current = current->right;
        }
        return result;
    }

    int height() const {
        if (!root) return 0;
        queue<pair<Node*, int>> q;
        q.push({root, 1});
        int h = 0;
        while (!q.empty()) {
            auto item = q.front(); q.pop();
            Node* n = item.first;
            h = max(h, item.second);
            if (n->left) q.push({n->left, item.second + 1});
            if (n->right) q.push({n->right, item.second + 1});
        }
        return h;
    }
};

// -------------------- Hash Table: Separate Chaining -------------------
class AssetHashTable {
private:
    struct Node {
        Asset* asset;
        Node* next;
        explicit Node(Asset* a) : asset(a), next(nullptr) {}
    };
    static const int BUCKET_COUNT = 11;
    Node** buckets;

public:
    AssetHashTable() : buckets(new Node*[BUCKET_COUNT]()) {}
    ~AssetHashTable() {
        for (int i = 0; i < BUCKET_COUNT; ++i) {
            Node* current = buckets[i];
            while (current) {
                Node* next = current->next;
                delete current;
                current = next;
            }
        }
        delete[] buckets;
    }
    AssetHashTable(const AssetHashTable&) = delete;
    AssetHashTable& operator=(const AssetHashTable&) = delete;

    int bucketOf(int id) const { return id % BUCKET_COUNT; }

    bool insert(Asset* asset) {
        int bucket = bucketOf(asset->id);
        Node* current = buckets[bucket];
        Node* previous = nullptr;
        while (current) {
            if (current->asset->id == asset->id) return false;
            previous = current;
            current = current->next;
        }
        Node* added = new Node(asset);
        if (!previous) buckets[bucket] = added;
        else previous->next = added;
        return true;
    }

    Asset* find(int id, int& probes) const {
        probes = 0;
        Node* current = buckets[bucketOf(id)];
        while (current) {
            ++probes;
            if (current->asset->id == id) return current->asset;
            current = current->next;
        }
        return nullptr;
    }

    void displayBuckets() const {
        cout << "Hash table: 12 assets in 11 buckets (id % 11)\n";
        for (int i = 0; i < BUCKET_COUNT; ++i) {
            cout << "bucket " << i << ":";
            Node* current = buckets[i];
            while (current) {
                cout << " " << current->asset->id;
                current = current->next;
            }
            if (buckets[i] && buckets[i]->next) cout << " <-- collision";
            cout << '\n';
        }
    }
};

// ---------------------------- Binary Heap -----------------------------
class RequestHeap {
private:
    ServiceRequest* data;
    int count;
    int capacity;

    static bool higherPriority(const ServiceRequest& a, const ServiceRequest& b) {
        if (a.urgency != b.urgency) return a.urgency > b.urgency;
        return a.arrival < b.arrival;
    }

    void swapItems(int a, int b) { swap(data[a], data[b]); }

    void grow() {
        int newCapacity = capacity * 2;
        ServiceRequest* bigger = new ServiceRequest[newCapacity];
        for (int i = 0; i < count; ++i) bigger[i] = data[i];
        delete[] data;
        data = bigger;
        capacity = newCapacity;
    }

public:
    RequestHeap() : data(new ServiceRequest[8]), count(0), capacity(8) {}
    ~RequestHeap() { delete[] data; }
    RequestHeap(const RequestHeap& other) : data(new ServiceRequest[other.capacity]), count(other.count), capacity(other.capacity) {
        for (int i = 0; i < count; ++i) data[i] = other.data[i];
    }
    RequestHeap& operator=(const RequestHeap&) = delete;

    bool empty() const { return count == 0; }
    int size() const { return count; }
    const ServiceRequest* top() const { return count ? &data[0] : nullptr; }

    bool contains(const string& id) const {
        for (int i = 0; i < count; ++i) if (data[i].id == id) return true;
        return false;
    }

    void push(const ServiceRequest& request) {
        if (count == capacity) grow();
        int i = count++;
        data[i] = request;
        while (i > 0) {
            int parent = (i - 1) / 2;
            if (!higherPriority(data[i], data[parent])) break;
            swapItems(i, parent);
            i = parent;
        }
    }

    ServiceRequest pop() {
        ServiceRequest result = data[0];
        data[0] = data[--count];
        int i = 0;
        while (true) {
            int left = 2 * i + 1, right = left + 1, best = i;
            if (left < count && higherPriority(data[left], data[best])) best = left;
            if (right < count && higherPriority(data[right], data[best])) best = right;
            if (best == i) break;
            swapItems(i, best);
            i = best;
        }
        return result;
    }

    vector<ServiceRequest> orderedCopy() const {
        RequestHeap copy(*this);
        vector<ServiceRequest> result;
        while (!copy.empty()) result.push_back(copy.pop());
        return result;
    }
};

// ----------------------------- Park Graph -----------------------------
class CityGraph {
private:
    vector<char> ids;
    vector<string> names;
    vector<vector<int>> adjacency;

public:
    CityGraph() {
        ids = {'A','B','C','D','E','F','G'};
        names = {"Parks Workshop", "Playground", "Picnic Area", "Garden Plaza",
                 "Fitness Trail", "Pond Gate", "Fenced Garden"};
        adjacency.resize(7);
        addLink('A','B');
        addLink('A','C');
        addLink('B','C');
        addLink('C','D');
        addLink('D','E');
        addLink('E','F');
        // G intentionally has no road link; it is isolated.
    }

    int indexOf(char id) const {
        for (int i = 0; i < static_cast<int>(ids.size()); ++i)
            if (ids[i] == static_cast<char>(toupper(static_cast<unsigned char>(id)))) return i;
        return -1;
    }

    string nameOf(char id) const {
        int i = indexOf(id);
        return i < 0 ? "Unknown location" : names[i];
    }

    bool valid(char id) const { return indexOf(id) != -1; }

    void addLink(char from, char to) {
        int a = indexOf(from), b = indexOf(to);
        if (a < 0 || b < 0) return;
        adjacency[a].push_back(b);
        adjacency[b].push_back(a);
    }

    bool shortestRoute(char from, char to, vector<char>& route) const {
        int start = indexOf(from), finish = indexOf(to);
        route.clear();
        if (start < 0 || finish < 0) return false;
        vector<bool> visited(ids.size(), false);
        vector<int> parent(ids.size(), -1);
        queue<int> q;
        visited[start] = true;
        q.push(start);
        while (!q.empty()) {
            int current = q.front(); q.pop();
            if (current == finish) break;
            for (int next : adjacency[current]) {
                if (!visited[next]) {
                    visited[next] = true;
                    parent[next] = current;
                    q.push(next);
                }
            }
        }
        if (!visited[finish]) return false;
        for (int at = finish; at != -1; at = parent[at]) route.push_back(ids[at]);
        reverse(route.begin(), route.end());
        return true;
    }

    void printRoute(const vector<char>& route) const {
        for (size_t i = 0; i < route.size(); ++i) {
            if (i) cout << " -> ";
            cout << route[i];
        }
        cout << " (" << (route.empty() ? 0 : route.size() - 1) << " road links)\n";
        cout << "Stops: ";
        for (size_t i = 0; i < route.size(); ++i) {
            if (i) cout << " > ";
            cout << nameOf(route[i]);
        }
        cout << '\n';
    }

    void displayAllLocationsAndLinks() const {
        cout << "LOCATIONS (A-G)\n";
        for (size_t i = 0; i < ids.size(); ++i) {
            cout << ids[i] << " - " << names[i];
            if (adjacency[i].empty()) cout << " (isolated; no road links)";
            cout << '\n';
        }
        cout << "ROAD LINKS (two-way)\n";
        for (size_t i = 0; i < ids.size(); ++i) {
            for (int neighbor : adjacency[i]) {
                if (static_cast<int>(i) < neighbor)
                    cout << ids[i] << " <-> " << ids[neighbor] << '\n';
            }
        }
    }
};

// ------------------------------ Merge Sort ----------------------------
static string lowerCopy(string value) {
    for (char& c : value) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
    return value;
}

static bool assetBefore(Asset* a, Asset* b) {
    string an = lowerCopy(a->name), bn = lowerCopy(b->name);
    if (an != bn) return an < bn;
    return a->id < b->id;
}

static void mergeAssets(vector<Asset*>& values, vector<Asset*>& temp, int left, int mid, int right) {
    int i = left, j = mid + 1, k = left;
    while (i <= mid && j <= right) {
        if (!assetBefore(values[j], values[i])) temp[k++] = values[i++];
        else temp[k++] = values[j++];
    }
    while (i <= mid) temp[k++] = values[i++];
    while (j <= right) temp[k++] = values[j++];
    for (int p = left; p <= right; ++p) values[p] = temp[p];
}

static void mergeSortAssets(vector<Asset*>& values, vector<Asset*>& temp, int left, int right) {
    if (left >= right) return;
    int mid = left + (right - left) / 2;
    mergeSortAssets(values, temp, left, mid);
    mergeSortAssets(values, temp, mid + 1, right);
    mergeAssets(values, temp, left, mid, right);
}

// ------------------------- Smart City System --------------------------
class SmartCitySystem {
private:
    // Declared first: owns assets and is destroyed last.
    vector<unique_ptr<Asset>> store_;
    AssetBST bst_;
    AssetHashTable hash_;
    RequestHeap heap_;
    CityGraph graph_;
    int nextArrival_ = 7;

    Asset* findAsset(int id) const {
        int probes = 0;
        return hash_.find(id, probes);
    }

    static void printAsset(const Asset* a) {
        if (!a) return;
        cout << "Asset " << a->id << " | " << a->name << " | " << a->location
             << " " << "";
        cout << "| status: " << a->status << '\n';
    }

    static bool parseInteger(const string& text, int& value) {
        if (text.empty()) return false;
        stringstream ss(text);
        ss >> value;
        return ss && ss.eof();
    }

    static string normalizeRequestId(string id) {
        if (id.size() > 1 && (id[0] == 'R' || id[0] == 'r')) id.erase(id.begin());
        return id;
    }

    static string displayRequestId(const string& id) {
        if (!id.empty() && (id[0] == 'R' || id[0] == 'r')) return id;
        return "R" + id;
    }

    bool requestIdPending(const string& id) const {
        return heap_.contains(id) || heap_.contains(displayRequestId(id));
    }

    void addInitialAsset(int id, const string& name, char location, const string& status) {
        auto asset = make_unique<Asset>();
        asset->id = id; asset->name = name; asset->location = location; asset->status = status;
        Asset* raw = asset.get();
        store_.push_back(move(asset));
        bst_.insert(raw);
        hash_.insert(raw);
    }

    void addInitialRequest(const string& id, int assetId, int urgency, int arrival) {
        heap_.push({id, assetId, urgency, arrival});
    }

    bool getRouteForRequest(const ServiceRequest& request, char depot, vector<char>& route) const {
        Asset* asset = findAsset(request.assetId);
        return asset && graph_.shortestRoute(depot, asset->location, route);
    }

    void printRequest(const ServiceRequest& r, int number) const {
        Asset* a = findAsset(r.assetId);
        cout << number << ". " << displayRequestId(r.id) << " | asset " << r.assetId;
        if (a) cout << " " << a->name;
        cout << " | urgency " << r.urgency << " | arrival #" << r.arrival << '\n';
    }

public:
    SmartCitySystem() {
        // This insertion order gives the documented BST height (4) and
        // average of 3.08 comparisons across the 12 demo asset IDs.
        addInitialAsset(1006, "Fitness Station", 'E', "Active");
        addInitialAsset(1003, "Park Bench", 'C', "Active");
        addInitialAsset(1001, "Swing Set", 'B', "Active");
        addInitialAsset(1002, "Slide Tower", 'B', "Damaged");
        addInitialAsset(1004, "Irrigation Valve", 'D', "Active");
        addInitialAsset(1005, "Park Bench", 'D', "Active");
        addInitialAsset(1010, "Irrigation Valve", 'E', "Active");
        addInitialAsset(1008, "Seesaw", 'B', "Active");
        addInitialAsset(1007, "Pond Gate Bench", 'F', "Active");
        addInitialAsset(1009, "Picnic Bench", 'C', "Active");
        addInitialAsset(1015, "Irrigation Valve", 'C', "Active");
        addInitialAsset(1011, "Garden Valve", 'G', "Active");

        addInitialRequest("5001", 1002, 5, 1);
        addInitialRequest("5002", 1004, 2, 2);
        addInitialRequest("5003", 1006, 4, 3);
        addInitialRequest("5004", 1003, 3, 4);
        addInitialRequest("5005", 1007, 3, 5);
        addInitialRequest("5006", 1011, 1, 6);
    }

    void assetEntry() {
        string line, name, locationText, status;
        int id;
        cout << "Asset ID (positive number): "; getline(cin, line);
        if (!parseInteger(line, id) || id <= 0) {
            cout << "Rejected: asset ID must be a positive whole number.\n"; return;
        }
        int comparisons = 0;
        if (bst_.find(id, comparisons)) {
            cout << "Rejected: asset ID " << id << " already exists. Nothing was changed.\n"; return;
        }
        cout << "Name: "; getline(cin, name);
        cout << "Location ID (e.g. B): "; getline(cin, locationText);
        if (locationText.size() != 1 || !graph_.valid(locationText[0])) {
            cout << "Rejected: unknown location '" << locationText << "'.\n"; return;
        }
        cout << "Status (blank = Active): "; getline(cin, status);
        if (status.empty()) status = "Active";
        auto asset = make_unique<Asset>();
        asset->id = id; asset->name = name; asset->location = static_cast<char>(toupper(static_cast<unsigned char>(locationText[0]))); asset->status = status;
        Asset* raw = asset.get();
        store_.push_back(move(asset));
        bst_.insert(raw);
        hash_.insert(raw);
        cout << "Asset " << id << " added successfully.\n";
    }

    void lookup() const {
        string line; int id;
        cout << "Asset ID to look up: "; getline(cin, line);
        if (!parseInteger(line, id)) {
            cout << "Invalid asset ID '" << line << "'. Enter a whole number.\n"; return;
        }
        int comparisons = 0, probes = 0;
        Asset* fromBST = bst_.find(id, comparisons);
        Asset* fromHash = hash_.find(id, probes);
        if (fromBST) {
            cout << "BST lookup : found (" << comparisons << " comparisons)\n";
            cout << "Asset " << fromBST->id << " | " << fromBST->name << " | " << fromBST->location << " " << graph_.nameOf(fromBST->location) << " | status: " << fromBST->status << '\n';
        } else cout << "BST lookup : not found (" << comparisons << " comparisons)\n";
        if (fromHash) {
            cout << "Hash lookup: found (bucket " << hash_.bucketOf(id) << ", " << probes << " chain probe" << (probes == 1 ? "" : "s") << ")\n";
            cout << "Asset " << fromHash->id << " | " << fromHash->name << " | " << fromHash->location << " " << graph_.nameOf(fromHash->location) << " | status: " << fromHash->status << '\n';
        } else cout << "Hash lookup: not found (bucket " << hash_.bucketOf(id) << ", " << probes << " probes)\n";
        if (fromBST && fromBST == fromHash) cout << "Both indexes returned the same asset record.\n";
    }

    void orderedListing() const {
        cout << "Asset IDs in ascending order (BST in-order traversal):\n";
        for (Asset* a : bst_.inOrder()) cout << a->id << " " << a->name << '\n';
    }

    void requestEntry() {
        string id, line; int assetId, urgency;
        cout << "Request ID: "; getline(cin, id);
        id = normalizeRequestId(id);
        if (id.empty()) { cout << "Rejected: request ID cannot be empty.\n"; return; }
        cout << "Asset ID: "; getline(cin, line);
        if (!parseInteger(line, assetId)) { cout << "Rejected: asset ID must be a whole number.\n"; return; }
        cout << "Urgency (1-5, 5 = highest): "; getline(cin, line);
        if (!parseInteger(line, urgency)) { cout << "Rejected: urgency must be a whole number from 1 to 5.\n"; return; }
        if (requestIdPending(id)) { cout << "Rejected: request ID " << displayRequestId(id) << " is already pending.\n"; return; }
        if (!findAsset(assetId)) { cout << "Rejected: asset " << assetId << " does not exist.\n"; return; }
        if (urgency < 1 || urgency > 5) { cout << "Rejected: urgency " << urgency << " is not between 1 and 5.\n"; return; }
        heap_.push({id, assetId, urgency, nextArrival_++});
        cout << "Request " << displayRequestId(id) << " queued for asset " << assetId << " with urgency " << urgency << ".\n";
    }

    void queuePreview() const {
        if (heap_.empty()) { cout << "The request queue is empty.\n"; return; }
        const ServiceRequest* next = heap_.top();
        Asset* a = findAsset(next->assetId);
        cout << "Next request: " << displayRequestId(next->id) << " (asset " << next->assetId;
        if (a) cout << " " << a->name;
        cout << ", urgency " << next->urgency << ", arrival #" << next->arrival << ")\n";
        vector<ServiceRequest> ordered = heap_.orderedCopy();
        cout << "All pending requests in service order (" << ordered.size() << "):\n";
        for (size_t i = 0; i < ordered.size(); ++i) printRequest(ordered[i], static_cast<int>(i + 1));
    }

    void routePreview() const {
        if (heap_.empty()) { cout << "Request ID (blank = next):\nDepot location ID (blank = A):\nThe request queue is empty, nothing to route.\n"; return; }
        string requestText, depotText;
        cout << "Request ID (blank = next): "; getline(cin, requestText);
        cout << "Depot location ID (blank = A): "; getline(cin, depotText);
        char depot = depotText.empty() ? 'A' : static_cast<char>(toupper(static_cast<unsigned char>(depotText[0])));
        if (!graph_.valid(depot)) {
            cout << "Invalid depot location '" << depotText << "'. Valid IDs: A B C D E F G\n";
            if (requestText.empty()) cout << "Request stays pending.\n";
            return;
        }
        ServiceRequest selected;
        bool found = false;
        if (requestText.empty()) { selected = *heap_.top(); found = true; }
        else {
            string wanted = normalizeRequestId(requestText);
            for (const auto& r : heap_.orderedCopy()) if (r.id == wanted) { selected = r; found = true; break; }
        }
        if (!found) { cout << "Request " << displayRequestId(requestText) << " is not pending.\n"; return; }
        Asset* a = findAsset(selected.assetId);
        cout << "Route preview for " << displayRequestId(selected.id) << " (asset " << selected.assetId;
        if (a) cout << " " << a->name << " at " << a->location << " " << graph_.nameOf(a->location);
        cout << "):\n";
        vector<char> route;
        if (!a || !graph_.shortestRoute(depot, a->location, route)) {
            cout << "NO ROUTE: " << (a ? graph_.nameOf(a->location) : "Asset location") << " cannot be reached from " << graph_.nameOf(depot) << " (" << depot << ") by any road link.\n";
            cout << "Request " << displayRequestId(selected.id) << " stays pending.\n";
            return;
        }
        graph_.printRoute(route);
    }

    void dispatchNext() {
        if (heap_.empty()) { cout << "The request queue is empty, nothing to dispatch.\n"; return; }
        vector<ServiceRequest> skipped;
        bool dispatched = false;
        while (!heap_.empty()) {
            ServiceRequest request = heap_.pop();
            Asset* asset = findAsset(request.assetId);
            vector<char> route;
            if (!asset || !graph_.shortestRoute('A', asset->location, route)) {
                cout << "Skipped " << displayRequestId(request.id) << " (asset " << request.assetId << ", urgency " << request.urgency << "): its location cannot be reached from depot A. It stays pending.\n";
                skipped.push_back(request);
                continue;
            }
            cout << "Dispatched " << displayRequestId(request.id) << " (urgency " << request.urgency << ", arrival #" << request.arrival << ") and removed it from the heap.\n";
            cout << "Route from depot A: ";
            for (size_t i = 0; i < route.size(); ++i) { if (i) cout << " -> "; cout << route[i]; }
            cout << " (" << route.size() - 1 << " road link" << (route.size() == 2 ? "" : "s") << ")\n";
            cout << "Stops: ";
            for (size_t i = 0; i < route.size(); ++i) { if (i) cout << " > "; cout << graph_.nameOf(route[i]); }
            cout << '\n';
            asset->status = "Service Dispatched";
            cout << "Asset status updated:\n";
            cout << "Asset " << asset->id << " | " << asset->name << " | " << asset->location << " " << graph_.nameOf(asset->location) << " | status: " << asset->status << '\n';
            dispatched = true;
            break;
        }
        for (const auto& r : skipped) heap_.push(r);
        if (!dispatched && !skipped.empty()) cout << "No pending request can currently be reached from depot A. All skipped requests remain pending.\n";
    }

    void sortedReport() const {
        vector<Asset*> values;
        for (const auto& asset : store_) values.push_back(asset.get());
        vector<Asset*> temp(values.size());
        if (!values.empty()) mergeSortAssets(values, temp, 0, static_cast<int>(values.size()) - 1);
        cout << "INSPECTION REPORT (sorted by name, then ID)\n";
        cout << "ID Name Location Status\n";
        for (Asset* a : values) cout << a->id << " " << a->name << " " << a->location << " " << graph_.nameOf(a->location) << " " << a->status << '\n';
    }

    void diagnostics() const {
        hash_.displayBuckets();
        cout << "BST: " << store_.size() << " nodes, height " << bst_.height() << '\n';
        double bstTotal = 0.0, hashTotal = 0.0;
        for (const auto& item : store_) {
            int comparisons = 0, probes = 0;
            bst_.find(item->id, comparisons);
            hash_.find(item->id, probes);
            bstTotal += comparisons;
            hashTotal += probes;
        }
        if (!store_.empty()) {
            cout << "Matching lookups of all " << store_.size() << " IDs: BST averages "
                 << fixed << setprecision(2) << bstTotal / store_.size()
                 << " comparisons, hash averages " << hashTotal / store_.size() << " probes.\n";
        }
    }

    // Menu 11: one screen that displays every current record in the system.
    void displayAllEntries() const {
        cout << "\n========== ALL PARKMAINT ENTRIES ==========\n";

        cout << "\n[1] ALL ASSETS (" << store_.size() << ")\n";
        cout << "ID | Name | Location | Status\n";
        for (const auto& item : store_) {
            const Asset* a = item.get();
            cout << a->id << " | " << a->name << " | " << a->location
                 << " - " << graph_.nameOf(a->location) << " | " << a->status << '\n';
        }

        vector<ServiceRequest> requests = heap_.orderedCopy();
        cout << "\n[2] ALL PENDING REQUESTS (" << requests.size() << ")\n";
        if (requests.empty()) cout << "No pending requests.\n";
        else {
            cout << "Request ID | Asset ID | Asset Name | Urgency | Arrival\n";
            for (const auto& r : requests) {
                Asset* a = findAsset(r.assetId);
                cout << displayRequestId(r.id) << " | " << r.assetId << " | "
                     << (a ? a->name : "Unknown asset") << " | " << r.urgency
                     << " | #" << r.arrival << '\n';
            }
        }

        cout << "\n[3] ALL LOCATIONS AND ROAD LINKS\n";
        graph_.displayAllLocationsAndLinks();
        cout << "\n========== END OF ALL ENTRIES ==========\n";
    }

    void run() {
        cout << "Dataset 'data': " << store_.size() << " assets, 7 locations, 6 links, " << heap_.size() << " requests. Depot: A\n";
        string choice;
        while (true) {
            cout << "\n========== PARKMAINT ==========" << '\n'
                 << "1. Asset entry\n"
                 << "2. Lookup\n"
                 << "3. Ordered listing\n"
                 << "4. Request entry\n"
                 << "5. Queue preview\n"
                 << "6. Route preview\n"
                 << "7. Dispatch\n"
                 << "8. Sorted report\n"
                 << "9. Exit\n"
                 << "10. Index diagnostics\n"
                 << "11. View ALL entries (assets, requests, locations, road links)\n"
                 << "Choice: ";
            if (!getline(cin, choice)) break;
            int option;
            if (!parseInteger(choice, option) || option < 1 || option > 11) {
                cout << "Invalid menu choice '" << choice << "'. Enter a number from 1 to 11.\n";
                continue;
            }
            switch (option) {
                case 1: assetEntry(); break;
                case 2: lookup(); break;
                case 3: orderedListing(); break;
                case 4: requestEntry(); break;
                case 5: queuePreview(); break;
                case 6: routePreview(); break;
                case 7: dispatchNext(); break;
                case 8: sortedReport(); break;
                case 9: cout << "Goodbye.\n"; return;
                case 10: diagnostics(); break;
                case 11: displayAllEntries(); break;
            }
        }
    }
};

int main() {
    SmartCitySystem system;
    system.run();
    return 0;
}
