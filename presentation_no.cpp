#include<iostream>
using namespace std;

int main(){

    int ID, group;
    cout << ">>> Presentation group calculator <<<\n\nEnter the last three digit of your Univarsity ID : " << endl;
    cin >> ID;
    cout << "Enter the total number of topic : " << endl;
    cin >> group;
    cout << "Congratualations, you are in group : " << (ID % group) + 1 << endl;
    
    return 0;
}