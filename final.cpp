#include<bits/stdc++.h>
using namespace std;

// Huffman Tree Node
struct Node
{
    char ch;
    int frequency;
    Node *left, *right;
    
    Node(char c, int freq) : ch(c), frequency(freq), left(nullptr), right(nullptr) {}
};

// Comparator for min-heap
struct Compare
{
    bool operator()(Node* a, Node* b)
    {
        return a->frequency > b->frequency;
    }
};

// Generate codes recursively
void generateCodes(Node* root, string code, unordered_map<char, string>& huffmanCodes)
{
    if(!root) return;
    
    if(!root->left && !root->right)
    {
        huffmanCodes[root->ch] = code.empty() ? "0" : code;
    }
    
    generateCodes(root->left, code + "0", huffmanCodes);
    generateCodes(root->right, code + "1", huffmanCodes);
}

// Build Huffman Tree from frequencies
Node* buildHuffmanTree(unordered_map<char, int>& freq)
{
    priority_queue<Node*, vector<Node*>, Compare> pq;
    
    for(auto& p : freq)
    {
        pq.push(new Node(p.first, p.second));
    }
    
    while(pq.size() > 1)
    {
        Node* left = pq.top(); 
        pq.pop();
        Node* right = pq.top(); 
        pq.pop();
        
        Node* merged = new Node('\0', left->frequency + right->frequency);
        merged->left = left;
        merged->right = right;
        pq.push(merged);
    }
    
    return pq.top();
}

// Serialize tree to string (preorder)
void serializeTree(Node* root, string& serialized)
{
    if(!root) return;
    
    if(!root->left && !root->right)
    {
        serialized += '1';
        serialized += root->ch;
    }
    else
    {
        serialized += '0';
        serializeTree(root->left, serialized);
        serializeTree(root->right, serialized);
    }
}

// Deserialize tree from string
Node* deserializeTree(const string& s, size_t &pos)
{
    if(pos >= s.size()) return nullptr;
    
    char marker = s[pos++];
    if(marker == '1')
    {
        char c = s[pos++];
        return new Node(c, 0);
    }
    else
    {
        Node* node = new Node('\0', 0);
        node->left = deserializeTree(s, pos);
        node->right = deserializeTree(s, pos);
        return node;
    }
}

// Pack bits into bytes and write to file
void writeBitsToFile(ofstream& fout, const string& bitString)
{
    int bitCount = (int)bitString.length();
    fout.write((char*)&bitCount, sizeof(int));
    
    int byteCount = (bitCount + 7) / 8;
    
    for(int i = 0; i < byteCount; i++)
    {
        unsigned char byte = 0;
        for(int j = 0; j < 8 && (i * 8 + j) < bitCount; j++)
        {
            if(bitString[i * 8 + j] == '1')
            {
                byte |= (1 << (7 - j));
            }
        }
        fout.write((char*)&byte, 1);
    }
}

// Read packed bits from file
string readBitsFromFile(ifstream& fin)
{
    int bitCount = 0;
    fin.read((char*)&bitCount, sizeof(int));
    if(!fin) return string();

    int byteCount = (bitCount + 7) / 8;
    vector<unsigned char> buffer(byteCount);
    if(byteCount > 0)
        fin.read((char*)buffer.data(), byteCount);

    string bits;
    bits.reserve(bitCount);
    for(int i = 0; i < bitCount; i++)
    {
        unsigned char byte = buffer[i / 8];
        int bitPos = 7 - (i % 8);
        bits += ((byte >> bitPos) & 1) ? '1' : '0';
    }
    return bits;
}

// Encode input.txt to encoded.txt
void encode()
{
    // Read input and count character frequencies
    ifstream fin("input.txt", ios::binary);
    if(!fin)
    {
        cerr << "Error opening input file." << endl;
        return;
    }
    
    unordered_map<char, int> freq;
    char ch;
    while(fin.get(ch)) freq[ch]++;
    fin.close();

    if(freq.empty())
    {
        cerr << "Input file is empty!" << endl;
        return;
    }

    // Build tree and generate codes
    Node* root = buildHuffmanTree(freq);
    unordered_map<char, string> huffmanCodes;
    generateCodes(root, "", huffmanCodes);

    // Display frequency table
    cout << "\n=== Huffman Frequency Table & Code Words ===" << endl;
    cout << left << setw(15) << "Character" << setw(12) << "Frequency" << "Code Word" << endl;
    cout << string(50, '-') << endl;
    
    vector<pair<char, int>> sortedFreq(freq.begin(), freq.end());
    sort(sortedFreq.begin(), sortedFreq.end(), 
         [](const pair<char, int>& a, const pair<char, int>& b)
         {
             return a.second > b.second;
         });
    
    for(auto& p : sortedFreq)
    {
        string charDisplay;
        if(p.first == '\n') charDisplay = "\\n (newline)";
        else if(p.first == '\t') charDisplay = "\\t (tab)";
        else if(p.first == '\r') charDisplay = "\\r (CR)";
        else if(p.first == ' ') charDisplay = "SPACE";
        else charDisplay = string(1, p.first);
        
        cout << left << setw(15) << charDisplay 
             << setw(12) << p.second 
             << huffmanCodes[p.first] << endl;
    }

    // Encode file to bit string
    fin.open("input.txt", ios::binary);
    string encodedBits;
    while(fin.get(ch))
    {
        encodedBits += huffmanCodes[ch];
    }
    fin.close();

    // Write to encoded.txt
    ofstream fout("encoded.txt", ios::binary);
    if(!fout)
    {
        cerr << "Error opening output file." << endl;
        return;
    }

    // Write tree
    string serializedTree;
    serializeTree(root, serializedTree);
    int treeSize = (int)serializedTree.length();
    fout.write((char*)&treeSize, sizeof(int));
    fout.write(serializedTree.data(), treeSize);

    // Write packed bits
    writeBitsToFile(fout, encodedBits);
    fout.close();

    // Show statistics
    ifstream inputFile("input.txt", ios::binary | ios::ate);
    ifstream encodedFile("encoded.txt", ios::binary | ios::ate);
    long inputSize = inputFile.tellg();
    long encodedSize = encodedFile.tellg();
    inputFile.close();
    encodedFile.close();

    int bitCount = (int)encodedBits.length();
    int packedBytes = (bitCount + 7) / 8;
    int overhead = 4 + treeSize + 4;

    cout << "\n=== Compression Statistics ===" << endl;
    cout << "Original file size:        " << inputSize << " bytes (" << (inputSize * 8) << " bits)" << endl;
    cout << "Encoded data (bitstream):  " << bitCount << " bits (" << packedBytes << " bytes)" << endl;
    cout << "Overhead (tree+headers):   " << overhead << " bytes" << endl;
    cout << "Total encoded file size:   " << encodedSize << " bytes" << endl;
    cout << "\nCompression ratio:         " << fixed << setprecision(2) 
         << (100.0 * encodedSize / inputSize) << "%" << endl;
    cout << "Space saved:               " << (inputSize - encodedSize) << " bytes ("
         << fixed << setprecision(2) << (100.0 * (inputSize - encodedSize) / inputSize) 
         << "%)" << endl;
    cout << "\nEncoding complete! File saved as 'encoded.txt'" << endl;
}

// Decode encoded.txt to decoded.txt
void decode()
{
    ifstream fin("encoded.txt", ios::binary);
    if(!fin)
    {
        cerr << "Error opening encoded file." << endl;
        return;
    }

    // Read tree
    int treeSize = 0;
    fin.read((char*)&treeSize, sizeof(int));
    if(!fin)
    {
        cerr << "Invalid encoded file (no tree size)." << endl;
        return;
    }
    
    string serializedTree(treeSize, '\0');
    fin.read(&serializedTree[0], treeSize);

    size_t pos = 0;
    Node* root = deserializeTree(serializedTree, pos);
    if(!root)
    {
        cerr << "Failed to rebuild Huffman tree." << endl;
        return;
    }

    // Read bits
    string bits = readBitsFromFile(fin);
    fin.close();

    ofstream fout("decoded.txt", ios::binary);
    if(!fout)
    {
        cerr << "Error creating decoded file." << endl;
        return;
    }

    // Handle single character case
    if(!root->left && !root->right)
    {
        for(size_t i = 0; i < bits.length(); ++i)
        {
            fout.put(root->ch);
        }
        fout.close();
        cout << "Decoded to decoded.txt" << endl;
        return;
    }

    // Decode bit stream
    Node* curr = root;
    for(char b : bits)
    {
        if(b == '0') curr = curr->left;
        else curr = curr->right;

        if(!curr)
        {
            cerr << "Decoding error: walked to null node." << endl;
            break;
        }
        
        if(!curr->left && !curr->right)
        {
            fout.put(curr->ch);
            curr = root;
        }
    }
    fout.close();
    cout << "Decoded to decoded.txt" << endl;
}

int main()
{
    cout << "Choose: (1) Encode  (2) Decode" << endl;
    int choice = 0;
    if(!(cin >> choice)) return 0;
    
    switch(choice)
    {
        case 1:
            encode();
            break;
        case 2:
            decode();
            break;
        default:
            cout << "Invalid choice" << endl;
            break;
    }

    return 0;
}
