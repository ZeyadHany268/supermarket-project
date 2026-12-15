#include<iostream>
#include <string>
#include <sstream>
#include <fstream>
#include <iomanip>

using namespace std;


//constants*//
const int customerNumber = 20; // Number of customers
const int maxNumOfProductsInOrder = 50; // Maximum number of products in each order
const int productsPerCategory = 15; // Number of products in each category
const int maxNumOfProducts = 50; // Maximum number of products that can be saved in the database
const int maxAttempts = 3; // Maximum number of login attempts
const int nOrders = 100; // Maximum number of orders users can make
int productNum = 0; // The total number of products
int loginId = 0; // To save the login ID
int orderCount = 1; // To keep track of the number of orders
//constants*//


//structs//
struct date {
    int day;
    int month;
    int year;
}; // struct for  date (fatma)
struct customerinfo {
    int id;
    string name;
    string phonenumber;
    string location;
}custmersdata[customerNumber];//struct for customers data (fatma)
struct productdata {
    int code;
    string name;
    string prodcategoryname;
    date productiondate;
    date expirationdate;
    double price;
    int quantity;
}allproductsdata[maxNumOfProducts];//struct for all products data (fatma)
struct category {
    string categoryname;
    productdata categoryprod[productsPerCategory];
}legumes, rice, fish, sauces, sweets, canned, cleaning, newProducts;//struct for categorys data (fatma)
struct order {
    int orderId; // unique identifier for each order
    int customerid;
    productdata listOfProducts[maxNumOfProductsInOrder];
    int quantity[maxNumOfProductsInOrder];
    int productcount;
    double totalprice;
}allOrders[nOrders];//structs for orders data (fatma)
//structs//


//**************functions*************//

void readdata();
void savedata();

//maryan
void DisplayProducts(category cat);// Function to display products in a specific category

void viewallproducts();//Function to view all products

void infaboutproducts();//Function to view the information about a product

void CustmerSearch();//function help admin to search for users(bouns)

//fatma
void viewproductsbycategory();//Function to view products classifed by categorys

void apllyChangesToCategories();//function to apply all modifications from products array to categories structs

void lessThanQuantity();//function to view products that have less quantity (bouns) 

void OpenCustomerData();//Function to load customer data from file to array

void OpenCategoryProducts();//function to upload categores data from file to array

void OpenAllProducts();//function to upload all products data from file to 

void SaveCustomerData();//function to save Customer Data to file

void SaveCategoryProducts();//function to save categores dat to file

void SaveAllProducts();//function to save all products Data to file

//zeyad
void coustemerlogin();// Function for customer login 

void custmermanue();// Function for the main menu of the user after login

void logout();//Function for customer Logout

void main_menu();//Function of the main menu of the app

void OpenOrders();//function to upload all orders data from file to

void SaveOrders();//function to save all orders Data to file

void clearscren();// function to clear screen

void deleteOrder();//function to delete orders (bouns)

void salesreport();// function to viwe sales report to the admin(bouns)

void nearExpiryReport();//Function to view products about to expire(bonus)

void restockProduct();//function to restock Product (change it's quantity)(bouns)

void filterProductsByPrice();//function to filter Products By Price(bouns)

void ordersStatistics();// Function to display order statistics for all customers(bouns)


//marie
order createOrder();//function to make order

order addToOrder(order existingOrder);// function to add to existing order

void reviewOrder(order existingOrder);//function to view existing order

void viewAllCustomers();// Function to view all customers for admin (bouns)

void deleteCustomer();// Function to delete a customer for admin (bouns)

//jana
order modifyOrder(order existingOrder);//function to edit existing order

void viewAllOrders();//fuction to viwe all orders

int selectOrder();//function to select an order

void displayWelcomeMessage();// Function to display a personalized welcome message for the logged-in customer

//alaa
double totalPrice(productdata products[], int productCount, int quantity[]);// function to calculate total price

void newcastomer();// Function to register a new customer (bonus)

void editcastomerinfo();// Function to edit customer information

void shownewinfo();// Function to show customer information

//abdalla
void deleteProduct();//function to delete product (bouns)

void editProduct();//function to edit product (bouns)

void addProduct();//function to add product (bouns)

void searchProduct();//function to ssearch for Product (bouns)

bool adminLogin();//function for admin log in (bouns)

void adminMenu(); //(bouns)

//**************functions*************//





int main() {

    readdata();

    main_menu();
    system("pause");
    return 0;
}




//**********functions declaration********//

//******** user functions *********//


//function to apply all modifications from products array to categories structs
void apllyChangesToCategories() {
    int a = 0, b = 0, c = 0, d = 0, e = 0, f = 0, g = 0, h = 0;

    for (int i = 0; i < productsPerCategory; i++) {
        legumes.categoryprod[i] = productdata{}; // إعادة تعيين إلى القيم الافتراضية
        rice.categoryprod[i] = productdata{};
        fish.categoryprod[i] = productdata{};
        sauces.categoryprod[i] = productdata{};
        sweets.categoryprod[i] = productdata{};
        canned.categoryprod[i] = productdata{};
        cleaning.categoryprod[i] = productdata{};
        newProducts.categoryprod[i] = productdata{};
    }
    for (int i = 0; i < productNum; i++)
    {
        if (allproductsdata[i].code != 0)
        {

            if (allproductsdata[i].prodcategoryname == "legumes")
            {
                legumes.categoryprod[a] = allproductsdata[i];
                a++;
            }
            else if (allproductsdata[i].prodcategoryname == "rice")
            {
                rice.categoryprod[b] = allproductsdata[i];
                b++;
            }
            else if (allproductsdata[i].prodcategoryname == "fish")
            {
                fish.categoryprod[c] = allproductsdata[i];
                c++;
            }
            else if (allproductsdata[i].prodcategoryname == "sauces")
            {
                sauces.categoryprod[d] = allproductsdata[i];
                d++;
            }
            else if (allproductsdata[i].prodcategoryname == "sweets")
            {
                sweets.categoryprod[e] = allproductsdata[i];
                e++;
            }
            else if (allproductsdata[i].prodcategoryname == "canned")
            {
                canned.categoryprod[f] = allproductsdata[i];
                f++;
            }
            else if (allproductsdata[i].prodcategoryname == "cleaning")
            {
                cleaning.categoryprod[g] = allproductsdata[i];
                g++;
            }
            else if (allproductsdata[i].prodcategoryname == "newproducts")
            {
                newProducts.categoryprod[h] = allproductsdata[i];
                h++;
            }
            else
            {
                cout << "invalid category name for product code" << allproductsdata[i].code;
            }

        }
        else
        {
            cout << "end of products";
            break;
        }
    }
    cout << "proucts are saved in categories succssefully";
}
// Function to display products in a specific category
void DisplayProducts(category cat)
{
    cout << "\n============================================\n";
    cout << "\t\t" << cat.categoryname << "\n";
    cout << "============================================\n";
    cout << left
        << setw(10) << "Code"
        << setw(25) << "Product Name"
        << setw(10) << "Price" << "\n";
    cout << "--------------------------------------------\n";
    for (int i = 0; i < productsPerCategory; i++) {
        if (cat.categoryprod[i].code == 0) break;
        cout << setw(10) << cat.categoryprod[i].code
            << setw(25) << cat.categoryprod[i].name
            << setw(10) << cat.categoryprod[i].price << "\n";
    }
    cout << "============================================\n";
}

// Function to view all products across all categories
void viewallproducts() {

    cout << "\n==================================================\n";
    cout << "               ALL PRODUCTS LISTING\n";
    cout << "==================================================\n";

    DisplayProducts(legumes);// viwe legumes cacategory products
    DisplayProducts(rice);// viwe rice cacategory products
    DisplayProducts(fish);// viwe fish cacategory products
    DisplayProducts(sauces);// viwe sauces cacategory products
    DisplayProducts(sweets);// viwe sweets cacategory products
    DisplayProducts(canned);// viwe canned cacategory products
    DisplayProducts(cleaning);// viwe cleaning cacategory products
    DisplayProducts(newProducts);//view new products 
}

// Function to view detailed information about a specific product
void infaboutproducts() {
    int ans;
    char answer = 'y';

    do {
        viewallproducts();
        cout << "\n ***************************************************************" << endl;
        cout << "Please enter the product code to know the information about it" << endl;
        cin >> ans;
        if (ans < 1 || ans > productNum) {
            cout << "Invalid product code" << endl;
            continue;
        }
        cout << left
            << setw(8) << "Code"
            << setw(20) << "Name"
            << setw(20) << "Production Date"
            << setw(20) << "Expiration Date"
            << setw(10) << "Price" << endl;
        cout << setw(8) << allproductsdata[ans - 1].code << setw(20) << allproductsdata[ans - 1].name
            << setw(20) << (to_string(allproductsdata[ans - 1].productiondate.day) + "/" +
                to_string(allproductsdata[ans - 1].productiondate.month) + "/" +
                to_string(allproductsdata[ans - 1].productiondate.year))
            << setw(20) << (to_string(allproductsdata[ans - 1].expirationdate.day) + "/" +
                to_string(allproductsdata[ans - 1].expirationdate.month) + "/" +
                to_string(allproductsdata[ans - 1].expirationdate.year))
            << setw(10) << allproductsdata[ans - 1].price << endl;

        cout << "Do you want to know the information about another product?(Y/N)" << endl;
        cin >> answer;
    } while (answer == 'y' || answer == 'Y');
}

// Function to browse products by category
void viewproductsbycategory() {
    int choice;
    char ans;

    do {
        clearscren();
        cout << "\n============================================\n";
        cout << "          Browse Products by Category\n";
        cout << "============================================\n";
        cout << "Available Categories:\n";
        cout << "1. Legumes\n";
        cout << "2. Rice\n";
        cout << "3. Fish\n";
        cout << "4. Sauces\n";
        cout << "5. Sweets\n";
        cout << "6. Canned Food\n";
        cout << "7. Cleaning Products\n";
        cout << "8. New Products\n";
        cout << "--------------------------------------------\n";
        cout << "Enter your choice (1-8): ";
        cin >> choice;
        switch (choice)
        {
        case 1:
            DisplayProducts(legumes);// viwe legumes cacategory products
            break;

        case 2:
            DisplayProducts(rice);// viwe rice cacategory products
            break;

        case 3:
            DisplayProducts(fish);// viwe fish cacategory products
            break;

        case 4:
            DisplayProducts(sauces);// viwe sauces cacategory products
            break;

        case 5:
            DisplayProducts(sweets);// viwe sweets cacategory products
            break;

        case 6:
            DisplayProducts(canned);// viwe canned cacategory products
            break;

        case 7:
            DisplayProducts(cleaning);// viwe cleaning cacategory products
            break;

        case 8:
        {//view new products 
            DisplayProducts(newProducts);
            break;
        }
        default:
            cout << "Invalid choice! Please select a number from 1 to 8.\n";
            continue;
        }

        cout << "\nWould you like to view another category? (Y/N): ";
        cin >> ans;
    } while (ans == 'y' || ans == 'Y');
    system("pause");

}

// Function for customer login
void coustemerlogin() {
    int id;
    string customername;
    bool loginSuccessful = false;
    int attempts = 0;

    while (attempts < maxAttempts)
    {
        cout << "\n============================================\n";
        cout << "          Customer Login\n";
        cout << "============================================\n";
        cout << "Please enter your credentials:\n";
        cout << "Customer ID: ";
        while (!(cin >> id)) {
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "Invalid input! ID must be a number." << endl;
            cout << "Enter ID: ";
        }

        cout << "Name: ";
        cin >> customername;

        for (int i = 0;i < customerNumber;i++) {
            if (custmersdata[i].name == customername && custmersdata[i].id == id) {
                cout << "\n--------------------------------------------\n";
                cout << "Login Successful!\n";
                loginId = custmersdata[i].id;
                displayWelcomeMessage();
                loginSuccessful = true;

                clearscren();
                custmermanue();
                return;
            }
        }
        if (!loginSuccessful)
        {
            attempts++;
            cout << "\nLogin failed! Invalid name or ID.\n";
            cout << "Attempts remaining: " << maxAttempts - attempts << "\n";
            cout << "--------------------------------------------\n";
            if (attempts < maxAttempts)
            {
                cout << "Please try again. Press any key to continue...\n";
                system("pause");
            }
            else
            {
                cout << "Maximum login attempts reached. Returning to main menu...\n";
                cout << "============================================\n";
                system("pause");
                return;

            }
        }
    }
}

// Function to display customer dashboard menu
void custmermanue() {

    int choice;//for the Menue


    do {
        clearscren();

        cout << "\n============================================\n";
        cout << "          Customer Dashboard\n";
        cout << "============================================\n";
        cout << "What would you like to do?\n";
        cout << "1. Browse All Products\n";
        cout << "2. Browse Products by Category\n";
        cout << "3. Filter Products by Price\n";
        cout << "4. Search for a Product\n";
        cout << "5. View Product Details\n";
        cout << "6. Create a New Order\n";
        cout << "7. View My Orders\n";
        cout << "8. View a Specific Order\n";
        cout << "9. Modify an Order\n";
        cout << "10. Delete an Order\n";
        cout << "11. Update My Profile\n";
        cout << "12. View My Profile\n";
        cout << "13. Logout\n";
        cout << "--------------------------------------------\n";
        cout << "Enter your choice (1-13): ";
        cin >> choice;

        switch (choice) {
        case 1:
            clearscren();
            viewallproducts();
            system("pause");
            break;
        case 2:
            viewproductsbycategory();
            break;
        case 3:
            filterProductsByPrice();
            break;
        case 4:
            searchProduct();
            break;
        case 5:
            clearscren();
            infaboutproducts();
            system("pause");
            break;
        case 6:
            clearscren();
            if (orderCount < nOrders) {
                allOrders[orderCount] = createOrder();
                orderCount++;
                system("pause");

            }
            else {
                cout << "Maximum number of orders reached!" << endl;
            }
            break;
        case 7:
            clearscren();
            viewAllOrders();
            system("pause");
            break;
        case 8:
        {
            clearscren();
            int orderId = selectOrder();
            if (orderId != -1) {
                reviewOrder(allOrders[orderId]);
            }
            system("pause");

            break;
        }

        case 9:
        {
            clearscren();
            int orderId = selectOrder();
            if (orderId != -1) {
                allOrders[orderId] = modifyOrder(allOrders[orderId]);
            }
            system("pause");

            break;
        }
        case 10:
            deleteOrder();
            system("pause");
            break;
        case 11:
            clearscren();
            editcastomerinfo();
            system("pause");

            break;
        case 12:
            clearscren();
            shownewinfo();
            system("pause");

            break;
        case 13:
            cout << "Are you sure you want to logout? (Y/N): ";
            char confirm;
            cin >> confirm;
            if (confirm == 'Y' || confirm == 'y') {
                logout();
                clearscren();
                return;
            }

        default:
            cout << "Invalid choice. Please try again." << endl;
        }




    } while (true);
}

// Function to display main menu
void main_menu() {

    int choice;
    do {
        system("cls");
        cout << "\n\n\t\t\t\t============================================\n";
        cout << "\t\t\t\t        Welcome to Online Supermarket System\n";
        cout << "\t\t\t\t============================================\n";
        cout << "Please select an option:\n";
        cout << "1. Admin Login\n";
        cout << "2. Customer Login\n";
        cout << "3. Register as a New Customer\n";
        cout << "4. Exit System\n";
        cout << "--------------------------------------------\n";
        cout << "Enter your choice (1-4): ";
        cin >> choice;
        switch (choice) {
        case 1:
            if (adminLogin())
                adminMenu();
            else
                cout << "Login failed.\n";
            break;
        case 2:
            coustemerlogin();
            break;
        case 3:
            newcastomer();
            break;
        case 4:

            cout << "Are you sure you want to exit? (Y/N): ";
            char confirm;
            cin >> confirm;
            if (confirm == 'Y' || confirm == 'y')
            {
                cout << "\n============================================\n";
                cout << "Thank you for using the Online Supermarket!\n";
                cout << "Saving data and exiting...\n";
                cout << "============================================\n";
                savedata();
                exit(0);
            }
            break;
        default:
            cout << "Invalid choice! Please select a number from 1 to 4.\n";
            cout << "--------------------------------------------\n";
            break;
        }

    } while (true);
}

// Function to log out customer
void logout() {
    loginId = 0;
    cout << "\n Logged out successfully!\n";
    cout << "Thank you for using the Online Supermarket System.\n";
    cout << "Redirecting to main menu...\n";
    cout << "--------------------------------------------\n";
}

// Function to create a new order
order createOrder()
{
    order newOrder;
    newOrder.customerid = loginId;
    newOrder.productcount = 0;
    newOrder.orderId = orderCount + 1;
    int chosenItem;
    int chosenQuantity;
    clearscren();
    cout << "\n============================================\n";
    cout << "          Create a New Order\n";
    cout << "============================================\n";
    viewallproducts();
    while (true)
    {

        cout << "Enter the code of the chosen product (enter 0 to finish order): ";
        cin >> chosenItem;
        if (newOrder.productcount == maxNumOfProductsInOrder)
        {
            cout << "Can't add more products, you've reached the maximum number of products" << endl;
            break;

        }
        // to check if the item chosen by the user is valid
        if (chosenItem < 0 || chosenItem > productNum)
        {
            cout << "Invalid product code!, you must enter a number from 1 to " << productNum << endl;
            continue;
        }
        else if (chosenItem == 0)
        {
            break; // finish order
        }

        newOrder.listOfProducts[newOrder.productcount] = allproductsdata[chosenItem - 1];
        if (allproductsdata[chosenItem - 1].quantity == 0)
        {
            cout << "Sorry, this product isn't available right now! " << endl;
            continue;
        }

        cout << "Enter quantity: ";
        cin >> chosenQuantity;
        // to check if the quantity entered is a positive number
        if (chosenQuantity <= 0)
        {
            cout << "Invalid quantity!, you must enter a positive number" << endl;
            continue;
        }
        // checking on the remaining quantity in the inventory
        if (allproductsdata[chosenItem - 1].quantity < chosenQuantity) {
            cout << "Not enough quantity available! Only " << allproductsdata[chosenItem - 1].quantity << " available." << endl;
            continue;
        }
        newOrder.quantity[newOrder.productcount] = chosenQuantity;

        allproductsdata[chosenItem - 1].quantity -= chosenQuantity; // Reducing products in inventory
        newOrder.productcount++;


    }
    newOrder.totalprice = totalPrice(newOrder.listOfProducts, newOrder.productcount, newOrder.quantity);
    cout << "Your order has been successfully recieved" << endl;
    reviewOrder(newOrder);

    apllyChangesToCategories();
    return newOrder;
}

// Function to add products to an existing order
order addToOrder(order existingOrder)
{
    int chosenItem;
    int chosenQuantity;

    cout << "\n============================================\n";
    cout << "          Add Product to Order\n";
    cout << "============================================\n";

    if (existingOrder.productcount == maxNumOfProductsInOrder)
    {
        cout << "Can't add more products, you've reached the maximum number of products" << endl;
        return existingOrder;
    }
    viewallproducts();
    while (true)
    {
        cout << "\n--------------------------------------------\n";
        cout << "Enter the product code: ";
        cin >> chosenItem;

        // to check if the item chosen by the user is valid
        if (chosenItem < 1 || chosenItem > productNum)
        {
            cout << "Invalid product code! Please enter a number from 1 to " << productNum << ".\n";
            cout << "--------------------------------------------\n";
            continue;
        }
        existingOrder.listOfProducts[existingOrder.productcount] = allproductsdata[chosenItem - 1];

        if (allproductsdata[chosenItem - 1].quantity == 0)
        {
            cout << "Sorry, this product isn't available right now! " << endl;
            continue;
        }
        cout << "Enter quantity: ";
        cin >> chosenQuantity;
        // to check if the quantity entered is a positive number
        if (chosenQuantity <= 0)
        {
            cout << "Invalid quantity!, you must enter a positive number " << endl;
            continue;

        }
        // checking on the remaining quantity in the inventory
        if (allproductsdata[chosenItem - 1].quantity < chosenQuantity) {
            cout << "Not enough quantity available! Only " << allproductsdata[chosenItem - 1].quantity << " available." << endl;
            continue;
        }

        existingOrder.quantity[existingOrder.productcount] = chosenQuantity;

        allproductsdata[chosenItem - 1].quantity -= chosenQuantity;// Reducing products in inventory
        existingOrder.productcount++;

        break; // to exit the loop when the user enters a valid item
    }
    existingOrder.totalprice = totalPrice(existingOrder.listOfProducts, existingOrder.productcount, existingOrder.quantity);
    cout << "Your order has been successfully modified " << endl;
    reviewOrder(existingOrder);

    apllyChangesToCategories();
    return existingOrder;
}

// Function to review order details
void reviewOrder(order existingOrder) {
    cout << "\n============================================\n";
    cout << "          Order Details (ID: " << existingOrder.orderId << ")\n";
    cout << "============================================\n";
    if (existingOrder.productcount == 0) {
        cout << "No items in this order.\n";
        cout << "--------------------------------------------\n";
        return;
    }
    cout << "\nCurrent Order Items:";
    cout << "\n--------------------------------------------------------" << endl;
    cout << left
        << setw(20) << "Product Name"
        << setw(15) << "Price"
        << setw(10) << "Quantity" << endl;
    cout << "----------------------------------------------------" << endl;

    for (int i = 0; i < existingOrder.productcount; i++) {
        cout << left
            << i + 1 << "-" << setw(20) << existingOrder.listOfProducts[i].name
            << setw(15) << existingOrder.listOfProducts[i].price
            << setw(10) << existingOrder.quantity[i] << endl;
    }

    cout << "--------------------------------------------------------" << endl;
    cout << "The Total Price is: " << existingOrder.totalprice << endl;

}

// Function to calculate total price of an order
double totalPrice(productdata products[], int productCount, int quantity[]) {
    double total = 0.0;
    for (int i = 0; i < productCount; i++) {
        total += products[i].price * quantity[i];
    }
    return total;
}

// Function to modify an existing order
order modifyOrder(order existingOrder) {
    int choice;




    do
    {
        clearscren();
        cout << "\n============================================\n";
        cout << "          Modify Order (ID: " << existingOrder.orderId << ")\n";
        cout << "============================================\n";

        reviewOrder(existingOrder);
        cout << "What would you like to do?\n";
        cout << "--------------------------------------------\n";
        cout << "1. Add an item\n";
        cout << "2. Remove an item\n";
        cout << "3. Change quantity of an item\n";
        cout << "4. Exit modifying\n";
        cout << "--------------------------------------------\n";
        cout << "Enter your choice (1-4): ";
        cin >> choice;

        switch (choice)
        {
        case 1:
            return addToOrder(existingOrder);
            break;
        case 2:

            int itemToRemove;
            cout << "Enter the number of the item to remove: ";
            cin >> itemToRemove;

            if (itemToRemove < 1 || itemToRemove > existingOrder.productcount) {
                cout << "Invalid item number!\n";
                continue;
            }

            allproductsdata[itemToRemove - 1].quantity += existingOrder.quantity[itemToRemove - 1];// return quantity to Store

            // Shift all elements after the removed item one position left
            for (int i = itemToRemove - 1; i < existingOrder.productcount - 1; i++) {
                existingOrder.listOfProducts[i] = existingOrder.listOfProducts[i + 1];
                existingOrder.quantity[i] = existingOrder.quantity[i + 1];
            }

            existingOrder.productcount--;
            // Recalculate total price
            existingOrder.totalprice = totalPrice(existingOrder.listOfProducts, existingOrder.productcount, existingOrder.quantity);

            cout << "\n============================================\n";
            cout << "Item removed successfully!\n";
            cout << "Total Price: " << existingOrder.totalprice << " EGP\n";
            cout << "============================================\n";


            break;
        case 3:
            int newquantity, chosenproduct;
            cout << "Which product you want to change its quantity?:";
            cin >> chosenproduct;
            if (chosenproduct < 1 || chosenproduct > existingOrder.productcount) {
                cout << "Invalid product number!\n";
                return existingOrder;
            }

            allproductsdata[chosenproduct - 1].quantity += existingOrder.quantity[chosenproduct - 1];// return quantity to Store

            cout << "Enter new quantity for " << existingOrder.listOfProducts[chosenproduct - 1].name << ":";
            cin >> newquantity;

            if (allproductsdata[chosenproduct - 1].quantity < newquantity) {
                cout << "Not enough quantity available! Only " << allproductsdata[chosenproduct - 1].quantity << " available." << endl;
                continue;
            }
            if (newquantity <= 0) {
                cout << "Quantity must be positive!\n";
                return existingOrder;
            }

            existingOrder.quantity[chosenproduct - 1] = newquantity;
            allproductsdata[chosenproduct - 1].quantity -= newquantity;

            // Recalculate total price
            existingOrder.totalprice = totalPrice(existingOrder.listOfProducts, existingOrder.productcount, existingOrder.quantity);

            cout << "\n============================================\n";
            cout << "Quantity updated successfully!\n";
            cout << "Total Price: " << existingOrder.totalprice << " EGP\n";
            cout << "============================================\n";

            break;
        case 4:
            cout << "Modifying cancelled!\n";
            return existingOrder;

        default:
            cout << "Invalid choice! Please select a number from 1 to 4.\n";
            cout << "--------------------------------------------\n";
            continue;

        }
    } while (true);
    apllyChangesToCategories();
    return existingOrder;
}

// Function to view all orders for the logged-in customer
void viewAllOrders() {
    clearscren();
    cout << "\n============================================\n";
    cout << "          My Orders\n";
    cout << "============================================\n";

    bool hasOrders = false;



    for (int i = 0; i < orderCount; i++) {
        if (allOrders[i].customerid == loginId) {
            hasOrders = true;
            cout << "\n--------------------------------------------------" << endl;
            cout << "Order ID: " << allOrders[i].orderId << endl;
            cout << "Total Price: " << allOrders[i].totalprice << " EGP" << endl;
            cout << "Number of Items: " << allOrders[i].productcount << endl;
            cout << "Items in this order:\n";
            cout << "----------------------------------------------------" << endl;
            cout << left
                << setw(20) << "Product Name"
                << setw(15) << "Price"
                << setw(10) << "Quantity" << endl;
            cout << "----------------------------------------------------" << endl;

            for (int j = 0; j < allOrders[i].productcount; j++) {
                cout << left
                    << setw(20) << allOrders[i].listOfProducts[j].name
                    << setw(15) << allOrders[i].listOfProducts[j].price
                    << setw(10) << allOrders[i].quantity[j] << endl;
            }
            cout << "---------------------------------------------------" << endl;
        }
    }
    if (!hasOrders) {
        cout << "No orders found for your account.\n";
        cout << "--------------------------------------------\n";
    }
    cout << "============================================\n";

}

// Function to select an order by ID
int selectOrder() {

    if (orderCount == 0) {
        cout << "\nNo orders exist yet." << endl;
        return -1;
    }


    int selectedId;
    cout << "\nEnter the Order ID you want to select: ";
    cin >> selectedId;

    for (int i = 0; i < orderCount; i++) {
        if (allOrders[i].orderId == selectedId && allOrders[i].customerid == loginId) {
            return i;
        }
    }

    cout << "\nInvalid Order ID " << endl;
    return -1;
}

// Function to edit customer information
void editcastomerinfo()
{
    cout << "\n============================================\n";
    cout << "          Update Profile\n";
    cout << "============================================\n";

    for (int i = 0;i < customerNumber;i++)
    {
        if (custmersdata[i].id == loginId)
        {
            while (true)
            {
                shownewinfo();
                int choise;

                cout << "What do you want to change ?\n";
                cout << "1. Name \n";
                cout << "2. Location\n";
                cout << "3. Phone Number\n";
                cout << "4. cancel\n";
                cout << "~Enter Your choise : ";
                cin >> choise;

                switch (choise)
                {
                case 1:
                    cout << "New Name: ";
                    cin >> custmersdata[i].name;
                    break;
                case 2:
                    cout << "New Location: ";
                    cin >> custmersdata[i].location;
                    break;
                case 3:
                    cout << "New Phone Number: ";
                    cin >> custmersdata[i].phonenumber;
                    break;
                case 4:
                    cout << "cancel";
                    return;
                default:
                    cout << "Ivaled choice chose number from 1~4 ";
                    continue;
                }

            }
        }
    }
    cout << "\n============================================\n";
    cout << "Profile updated successfully!\n";
    cout << "--------------------------------------------\n";
    shownewinfo();
}

// Function to display customer profile
void shownewinfo()
{

    for (int i = 0;i < customerNumber;i++)
    {

        if (custmersdata[i].id == loginId) {
            cout << "\n============================================\n";
            cout << "          My Profile\n";
            cout << "============================================\n";
            cout << "ID: " << custmersdata[i].id << "\n";
            cout << "Name: " << custmersdata[i].name << "\n";
            cout << "Location: " << custmersdata[i].location << "\n";
            cout << "Phone: " << custmersdata[i].phonenumber << "\n";
            cout << "--------------------------------------------\n";
        }
    }

}

// Function to delete an order
void deleteOrder() {
    clearscren();
    cout << "\n============================================\n";
    cout << "          Delete an Order\n";
    cout << "============================================\n";
    if (orderCount == 0) {
        cout << "No orders exist to delete." << endl;
        return;
    }

    viewAllOrders();

    int orderIdToDelete;
    cout << "\n--------------------------------------------\n";
    cout << "Enter the Order ID to delete: ";
    cin >> orderIdToDelete;

    // Find the order 
    int orderIndex = -1;
    for (int i = 0; i < orderCount; i++)
    {
        if (allOrders[i].orderId == orderIdToDelete && allOrders[i].customerid == loginId) {
            orderIndex = i;
            break;
        }
    }

    if (orderIndex == -1) {
        cout << "Order not found or you don't have permission to delete this order.\n";
        cout << "--------------------------------------------\n";        return;
    }

    // Confirm deletion
    char confirm;
    cout << "Are you sure you want to delete Order ID " << orderIdToDelete << "? (Y/N): ";    cin >> confirm;

    if (confirm == 'Y' || confirm == 'y')
    {
        // Return quantities to inventory
        for (int j = 0; j < allOrders[orderIndex].productcount; j++)
        {
            int productCode = allOrders[orderIndex].listOfProducts[j].code;
            int quantity = allOrders[orderIndex].quantity[j];

            // Find the product in allproductsdata and add back the quantity
            for (int k = 0; k < productNum; k++) {
                if (allproductsdata[k].code == productCode) {
                    allproductsdata[k].quantity += quantity;
                    break;
                }
            }
        }





        // Shift all orders after the deleted one one position left
        for (int i = orderIndex; i < orderCount - 1; i++) {
            allOrders[i] = allOrders[i + 1];

        }
        orderCount--;
        cout << "\n============================================\n";
        cout << "Order ID " << orderIdToDelete << " deleted successfully!\n";
        cout << "============================================\n";
    }
    else
    {
        cout << "Order deletion cancelled." << endl;
    }
    apllyChangesToCategories();
    system("pause");
}

// Function to filter products by price range
void filterProductsByPrice() {
    clearscren();
    cout << "\n============================================\n";
    cout << "          Filter Products by Price\n";
    cout << "============================================\n";
    double minPrice, maxPrice;
    cout << "Enter minimum price: ";
    cin >> minPrice;
    cout << "Enter maximum price: ";
    cin >> maxPrice;

    cout << "\nProducts within price range " << minPrice << " to " << maxPrice << ":\n";
    cout << left
        << setw(10) << "Code"
        << setw(25) << "Name"
        << setw(15) << "Price (EGP)" << "\n";
    cout << "--------------------------------------------\n";

    bool found = false;
    for (int i = 0; i < productNum; i++) {
        if (allproductsdata[i].code != 0 && allproductsdata[i].price >= minPrice && allproductsdata[i].price <= maxPrice) {
            cout << setw(10) << allproductsdata[i].code
                << setw(25) << allproductsdata[i].name
                << setw(15) << allproductsdata[i].price << "\n";
            found = true;
        }
    }
    if (!found) {
        cout << "No products found in this price range.\n";
    }
    cout << "============================================\n";
    system("pause");
}

// Function to register a new customer
void newcastomer()
{
    cout << "\n============================================\n";
    cout << "          Register New Customer\n";
    cout << "============================================\n";
    int emptyIndex = -1;
    for (int i = 0; i < customerNumber; i++) {
        if (custmersdata[i].id == 0) {
            emptyIndex = i;
            break;
        }
    }

    if (emptyIndex == -1) {
        cout << "Cannot register new customer - database is full!" << endl;
        return;
    }



    custmersdata[emptyIndex].id = emptyIndex + 1;

    cout << "Please enter your information:\n";
    cout << "--------------------------------------------\n";
    cout << "Name: ";
    cin >> custmersdata[emptyIndex].name;
    cout << "Location: ";
    cin >> custmersdata[emptyIndex].location;
    cout << "Phone Number: ";
    cin >> custmersdata[emptyIndex].phonenumber;
    loginId = custmersdata[emptyIndex].id;
    cout << "\n============================================\n";
    cout << "Registration successful!\n";
    cout << "Your Customer ID is: " << custmersdata[emptyIndex].id << "\n";
    cout << "Please remember this ID for future logins.\n";
    cout << "--------------------------------------------\n";
    shownewinfo();
    system("pause");

    clearscren();



    custmermanue();
    return;
}

// Function to display a personalized welcome message for the logged-in customer
void displayWelcomeMessage() {
    clearscren();
    cout << "\n============================================\n";
    cout << "          Welcome to Supermarket System\n";
    cout << "============================================\n";
    for (int i = 0; i < customerNumber; i++) {
        if (custmersdata[i].id == loginId) {
            cout << "Welcome back, " << custmersdata[i].name << "!\n";
            cout << "~Phone: " << custmersdata[i].phonenumber << "\n";
            cout << "~Address: " << custmersdata[i].location << "\n";
            cout << "--------------------------------------------\n";
            int customerOrders = 0;
            for (int j = 0; j < orderCount; j++) {
                if (allOrders[j].customerid == loginId) {
                    customerOrders++;
                }
            }
            cout << "You have made " << customerOrders << " order(s) so far.\n";
            cout << "Thank you for shopping with us!\n";
            break;
        }
    }
    cout << "============================================\n";
    system("pause");
}




//********* load&save data functions *********//


// Function to load customer data from file
void OpenCustomerData()
{
    ifstream customerfile("D:\\final sp project\\data files\\custmerdatafile.txt");

    if (!customerfile.is_open()) {
        cerr << "Error opening file!" << endl;
        return;
    }
    string line;
    int customerIndex = 0;

    while (getline(customerfile, line) && customerIndex < customerNumber) {
        istringstream iss(line); // Split the line into parts
        iss >> custmersdata[customerIndex].id
            >> custmersdata[customerIndex].name
            >> custmersdata[customerIndex].phonenumber
            >> custmersdata[customerIndex].location;
        customerIndex++;
    }

    customerfile.close();
}

// Function to load category products from file
void OpenCategoryProducts()
{
    ifstream productfile("D:\\final sp project\\data files\\productsdatafile.txt");

    if (!productfile.is_open()) {
        cerr << "Error opening file!" << endl;
        return;
    }
    string line;

    // legumes products
    if (getline(productfile, line)) {
        legumes.categoryname = line;  // Set category name ("Fish")

        int productIndex = 0;
        while (getline(productfile, line) && productIndex < productsPerCategory) {
            if (line.empty()) break;  // Stop if empty line

            istringstream iss(line);
            iss >> legumes.categoryprod[productIndex].code
                >> legumes.categoryprod[productIndex].name
                >> legumes.categoryprod[productIndex].prodcategoryname
                >> legumes.categoryprod[productIndex].quantity
                >> legumes.categoryprod[productIndex].productiondate.day
                >> legumes.categoryprod[productIndex].productiondate.month
                >> legumes.categoryprod[productIndex].productiondate.year
                >> legumes.categoryprod[productIndex].expirationdate.day
                >> legumes.categoryprod[productIndex].expirationdate.month
                >> legumes.categoryprod[productIndex].expirationdate.year
                >> legumes.categoryprod[productIndex].price;

            productIndex++;
        }
    }
    else {
        cerr << "Error: Product file is empty!" << endl;
    }

    // rice products
    if (getline(productfile, line)) {
        rice.categoryname = line;  // Set category name ("Fish")

        int productIndex = 0;
        while (getline(productfile, line) && productIndex < productsPerCategory) {
            if (line.empty()) break;  // Stop if empty line

            istringstream iss(line);
            iss >> rice.categoryprod[productIndex].code
                >> rice.categoryprod[productIndex].name
                >> rice.categoryprod[productIndex].prodcategoryname
                >> rice.categoryprod[productIndex].quantity
                >> rice.categoryprod[productIndex].productiondate.day
                >> rice.categoryprod[productIndex].productiondate.month
                >> rice.categoryprod[productIndex].productiondate.year
                >> rice.categoryprod[productIndex].expirationdate.day
                >> rice.categoryprod[productIndex].expirationdate.month
                >> rice.categoryprod[productIndex].expirationdate.year
                >> rice.categoryprod[productIndex].price;

            productIndex++;
        }
    }
    else {
        cerr << "Error: Product file is empty!" << endl;
    }

    // fish products
    if (getline(productfile, line)) {
        fish.categoryname = line;  // Set category name ("Fish")

        int productIndex = 0;
        while (getline(productfile, line) && productIndex < productsPerCategory) {
            if (line.empty()) break;  // Stop if empty line

            istringstream iss(line);
            iss >> fish.categoryprod[productIndex].code
                >> fish.categoryprod[productIndex].name
                >> fish.categoryprod[productIndex].prodcategoryname
                >> fish.categoryprod[productIndex].quantity
                >> fish.categoryprod[productIndex].productiondate.day
                >> fish.categoryprod[productIndex].productiondate.month
                >> fish.categoryprod[productIndex].productiondate.year
                >> fish.categoryprod[productIndex].expirationdate.day
                >> fish.categoryprod[productIndex].expirationdate.month
                >> fish.categoryprod[productIndex].expirationdate.year
                >> fish.categoryprod[productIndex].price;

            productIndex++;
        }
    }
    else {
        cerr << "Error: Product file is empty!" << endl;
    }

    // sauces products
    if (getline(productfile, line)) {
        sauces.categoryname = line;  // Set category name ("Fish")

        int productIndex = 0;
        while (getline(productfile, line) && productIndex < productsPerCategory) {
            if (line.empty()) break;  // Stop if empty line

            istringstream iss(line);
            iss >> sauces.categoryprod[productIndex].code
                >> sauces.categoryprod[productIndex].name
                >> sauces.categoryprod[productIndex].prodcategoryname
                >> sauces.categoryprod[productIndex].quantity
                >> sauces.categoryprod[productIndex].productiondate.day
                >> sauces.categoryprod[productIndex].productiondate.month
                >> sauces.categoryprod[productIndex].productiondate.year
                >> sauces.categoryprod[productIndex].expirationdate.day
                >> sauces.categoryprod[productIndex].expirationdate.month
                >> sauces.categoryprod[productIndex].expirationdate.year
                >> sauces.categoryprod[productIndex].price;

            productIndex++;
        }
    }
    else {
        cerr << "Error: Product file is empty!" << endl;
    }

    // sweets products
    if (getline(productfile, line)) {
        sweets.categoryname = line;  // Set category name ("Fish")

        int productIndex = 0;
        while (getline(productfile, line) && productIndex < productsPerCategory) {
            if (line.empty()) break;  // Stop if empty line

            istringstream iss(line);
            iss >> sweets.categoryprod[productIndex].code
                >> sweets.categoryprod[productIndex].name
                >> sweets.categoryprod[productIndex].prodcategoryname
                >> sweets.categoryprod[productIndex].quantity
                >> sweets.categoryprod[productIndex].productiondate.day
                >> sweets.categoryprod[productIndex].productiondate.month
                >> sweets.categoryprod[productIndex].productiondate.year
                >> sweets.categoryprod[productIndex].expirationdate.day
                >> sweets.categoryprod[productIndex].expirationdate.month
                >> sweets.categoryprod[productIndex].expirationdate.year
                >> sweets.categoryprod[productIndex].price;

            productIndex++;
        }
    }
    else {
        cerr << "Error: Product file is empty!" << endl;
    }

    //canned products 
    if (getline(productfile, line)) {
        canned.categoryname = line;  // Set category name ("Fish")

        int productIndex = 0;
        while (getline(productfile, line) && productIndex < productsPerCategory) {
            if (line.empty()) break;  // Stop if empty line

            istringstream iss(line);
            iss >> canned.categoryprod[productIndex].code
                >> canned.categoryprod[productIndex].name
                >> canned.categoryprod[productIndex].prodcategoryname
                >> canned.categoryprod[productIndex].quantity
                >> canned.categoryprod[productIndex].productiondate.day
                >> canned.categoryprod[productIndex].productiondate.month
                >> canned.categoryprod[productIndex].productiondate.year
                >> canned.categoryprod[productIndex].expirationdate.day
                >> canned.categoryprod[productIndex].expirationdate.month
                >> canned.categoryprod[productIndex].expirationdate.year
                >> canned.categoryprod[productIndex].price;

            productIndex++;
        }
    }
    else {
        cerr << "Error: Product file is empty!" << endl;
    }

    //cleaning products 
    if (getline(productfile, line)) {
        cleaning.categoryname = line;  // Set category name ("Fish")

        int productIndex = 0;
        while (getline(productfile, line) && productIndex < productsPerCategory) {
            if (line.empty()) break;  // Stop if empty line

            istringstream iss(line);
            iss >> cleaning.categoryprod[productIndex].code
                >> cleaning.categoryprod[productIndex].name
                >> cleaning.categoryprod[productIndex].prodcategoryname
                >> cleaning.categoryprod[productIndex].quantity
                >> cleaning.categoryprod[productIndex].productiondate.day
                >> cleaning.categoryprod[productIndex].productiondate.month
                >> cleaning.categoryprod[productIndex].productiondate.year
                >> cleaning.categoryprod[productIndex].expirationdate.day
                >> cleaning.categoryprod[productIndex].expirationdate.month
                >> cleaning.categoryprod[productIndex].expirationdate.year
                >> cleaning.categoryprod[productIndex].price;

            productIndex++;
        }
    }
    else {
        cerr << "Error: Product file is empty!" << endl;
    }

    if (getline(productfile, line)) {
        newProducts.categoryname = line;  // Set category name ("Fish")

        int productIndex = 0;
        while (getline(productfile, line) && productIndex < productsPerCategory) {
            if (line.empty()) break;  // Stop if empty line

            istringstream iss(line);
            iss >> newProducts.categoryprod[productIndex].code
                >> newProducts.categoryprod[productIndex].name
                >> newProducts.categoryprod[productIndex].prodcategoryname
                >> newProducts.categoryprod[productIndex].quantity
                >> newProducts.categoryprod[productIndex].productiondate.day
                >> newProducts.categoryprod[productIndex].productiondate.month
                >> newProducts.categoryprod[productIndex].productiondate.year
                >> newProducts.categoryprod[productIndex].expirationdate.day
                >> newProducts.categoryprod[productIndex].expirationdate.month
                >> newProducts.categoryprod[productIndex].expirationdate.year
                >> newProducts.categoryprod[productIndex].price;

            productIndex++;
        }
    }
    else {
        cerr << "Error: Product file is empty!" << endl;
    }

    productfile.close();
}
// Function to load all products from file
void OpenAllProducts()
{
    ifstream allproductsfile("D:\\final sp project\\data files\\allproductsdatawithoutcategory.txt");
    if (!allproductsfile.is_open()) {
        cerr << "Error opening file!" << endl;
        return;
    }

    string line;

    while (getline(allproductsfile, line) && productNum < maxNumOfProducts) {
        if (line.empty()) break;  // Stop if empty line
        istringstream iss(line); // Split the line into parts
        iss >> allproductsdata[productNum].code
            >> allproductsdata[productNum].name
            >> allproductsdata[productNum].prodcategoryname
            >> allproductsdata[productNum].quantity
            >> allproductsdata[productNum].productiondate.day
            >> allproductsdata[productNum].productiondate.month
            >> allproductsdata[productNum].productiondate.year
            >> allproductsdata[productNum].expirationdate.day
            >> allproductsdata[productNum].expirationdate.month
            >> allproductsdata[productNum].expirationdate.year
            >> allproductsdata[productNum].price;

        productNum++;
    }

    allproductsfile.close();
}

// Function to load orders from file
void OpenOrders() {
    ifstream orderfile("D:\\final sp project\\data files\\ordersdatafile.txt");
    if (!orderfile.is_open()) {
        cerr << "Error opening orders file!" << endl;
        return;
    }

    string line;
    orderCount = 0; // Initialize order count to 0

    while (getline(orderfile, line) && orderCount < nOrders) {
        if (line.empty()) continue;

        istringstream iss(line);

        // Read order header info
        if (!(iss >> allOrders[orderCount].customerid >> allOrders[orderCount].orderId
            >> allOrders[orderCount].productcount >> allOrders[orderCount].totalprice)) {
            cerr << "Error reading order header for line: " << line << endl;
            continue;
        }

        // Read products in this order
        for (int i = 0; i < allOrders[orderCount].productcount && i < maxNumOfProductsInOrder; i++) {
            if (!(iss >> allOrders[orderCount].listOfProducts[i].code)) {
                cerr << "Error reading product code for order " << allOrders[orderCount].orderId << endl;
                break;
            }

            iss >> allOrders[orderCount].listOfProducts[i].name
                >> allOrders[orderCount].listOfProducts[i].productiondate.day
                >> allOrders[orderCount].listOfProducts[i].productiondate.month
                >> allOrders[orderCount].listOfProducts[i].productiondate.year
                >> allOrders[orderCount].listOfProducts[i].expirationdate.day
                >> allOrders[orderCount].listOfProducts[i].expirationdate.month
                >> allOrders[orderCount].listOfProducts[i].expirationdate.year
                >> allOrders[orderCount].listOfProducts[i].price
                >> allOrders[orderCount].quantity[i];
        }

        orderCount++; // Increment order count after successfully reading an order
    }

    orderfile.close();

}

// Function to save customer data to file
void SaveCustomerData()
{
    ofstream customerfile("D:\\final sp project\\data files\\custmerdatafile.txt");
    if (!customerfile.is_open()) {
        cerr << "ERROR: Could not open customer file for writing!" << endl;
    }
    else {
        for (int i = 0; i < customerNumber; i++) {
            if (custmersdata[i].id != 0) { // Only save valid customers
                customerfile << custmersdata[i].id << " "
                    << custmersdata[i].name << " "
                    << custmersdata[i].phonenumber << " "
                    << custmersdata[i].location << "\n";

                if (customerfile.fail()) {
                    cerr << "ERROR: Failed to write customer " << custmersdata[i].id << endl;
                    customerfile.clear();
                }
            }
        }
        customerfile.close();
        cout << "Customer data saved successfully!" << endl;
    }
}

// Function to save category products to file
void SaveCategoryProducts()
{
    ofstream productfile("D:\\final sp project\\data files\\productsdatafile.txt");
    if (!productfile.is_open()) {
        cerr << "ERROR: Could not open product categories file for writing!" << endl;
    }
    else {
        // Save legumes

        if (!(productfile << legumes.categoryname << "\n")) {
            cerr << "ERROR: Failed to write category name!" << endl;
            productfile.clear();  // Reset error flags
        }

        for (int i = 0; i < productsPerCategory && legumes.categoryprod[i].code != 0; i++) {
            productfile << legumes.categoryprod[i].code << " "
                << legumes.categoryprod[i].name << " "
                << legumes.categoryprod[i].prodcategoryname << " "
                << legumes.categoryprod[i].quantity << " "
                << legumes.categoryprod[i].productiondate.day << " "
                << legumes.categoryprod[i].productiondate.month << " "
                << legumes.categoryprod[i].productiondate.year << " "
                << legumes.categoryprod[i].expirationdate.day << " "
                << legumes.categoryprod[i].expirationdate.month << " "
                << legumes.categoryprod[i].expirationdate.year << " "
                << legumes.categoryprod[i].price << "\n";
            if (productfile.fail()) {
                cerr << "ERROR: Failed to write product " << legumes.categoryprod[i].code << endl;
                productfile.clear();
            }
        }
        productfile << "\n";

        // Save rice

        if (!(productfile << rice.categoryname << "\n")) {
            cerr << "ERROR: Failed to write category name!" << endl;
            productfile.clear();  // Reset error flags
        }
        for (int i = 0; i < productsPerCategory && rice.categoryprod[i].code != 0; i++) {
            productfile << rice.categoryprod[i].code << " "
                << rice.categoryprod[i].name << " "
                << rice.categoryprod[i].prodcategoryname << " "
                << rice.categoryprod[i].quantity << " "
                << rice.categoryprod[i].productiondate.day << " "
                << rice.categoryprod[i].productiondate.month << " "
                << rice.categoryprod[i].productiondate.year << " "
                << rice.categoryprod[i].expirationdate.day << " "
                << rice.categoryprod[i].expirationdate.month << " "
                << rice.categoryprod[i].expirationdate.year << " "
                << rice.categoryprod[i].price << "\n";
            if (productfile.fail()) {
                cerr << "ERROR: Failed to write product " << rice.categoryprod[i].code << endl;
                productfile.clear();
            }
        }
        productfile << "\n";

        // Save fish

        if (!(productfile << fish.categoryname << "\n")) {
            cerr << "ERROR: Failed to write category name!" << endl;
            productfile.clear();  // Reset error flags
        }
        for (int i = 0; i < productsPerCategory && fish.categoryprod[i].code != 0; i++) {
            productfile << fish.categoryprod[i].code << " "
                << fish.categoryprod[i].name << " "
                << fish.categoryprod[i].prodcategoryname << " "
                << fish.categoryprod[i].quantity << " "
                << fish.categoryprod[i].productiondate.day << " "
                << fish.categoryprod[i].productiondate.month << " "
                << fish.categoryprod[i].productiondate.year << " "
                << fish.categoryprod[i].expirationdate.day << " "
                << fish.categoryprod[i].expirationdate.month << " "
                << fish.categoryprod[i].expirationdate.year << " "
                << fish.categoryprod[i].price << "\n";
            if (productfile.fail()) {
                cerr << "ERROR: Failed to write product " << fish.categoryprod[i].code << endl;
                productfile.clear();
            }
        }
        productfile << "\n";

        // Save sauces      

        if (!(productfile << sauces.categoryname << "\n")) {
            cerr << "ERROR: Failed to write category name!" << endl;
            productfile.clear();  // Reset error flags
        }
        for (int i = 0; i < productsPerCategory && sauces.categoryprod[i].code != 0; i++) {
            productfile << sauces.categoryprod[i].code << " "
                << sauces.categoryprod[i].name << " "
                << sauces.categoryprod[i].prodcategoryname << " "
                << sauces.categoryprod[i].quantity << " "
                << sauces.categoryprod[i].productiondate.day << " "
                << sauces.categoryprod[i].productiondate.month << " "
                << sauces.categoryprod[i].productiondate.year << " "
                << sauces.categoryprod[i].expirationdate.day << " "
                << sauces.categoryprod[i].expirationdate.month << " "
                << sauces.categoryprod[i].expirationdate.year << " "
                << sauces.categoryprod[i].price << "\n";

            if (productfile.fail()) {
                cerr << "ERROR: Failed to write product " << sauces.categoryprod[i].code << endl;
                productfile.clear();
            }
        }
        productfile << "\n";

        // Save sweets&snacks      

        if (!(productfile << sweets.categoryname << "\n")) {
            cerr << "ERROR: Failed to write category name!" << endl;
            productfile.clear();  // Reset error flags
        }
        for (int i = 0; i < productsPerCategory && sweets.categoryprod[i].code != 0; i++) {
            productfile << sweets.categoryprod[i].code << " "
                << sweets.categoryprod[i].name << " "
                << sweets.categoryprod[i].prodcategoryname << " "
                << sweets.categoryprod[i].quantity << " "
                << sweets.categoryprod[i].productiondate.day << " "
                << sweets.categoryprod[i].productiondate.month << " "
                << sweets.categoryprod[i].productiondate.year << " "
                << sweets.categoryprod[i].expirationdate.day << " "
                << sweets.categoryprod[i].expirationdate.month << " "
                << sweets.categoryprod[i].expirationdate.year << " "
                << sweets.categoryprod[i].price << "\n";
            if (productfile.fail()) {
                cerr << "ERROR: Failed to write product " << sweets.categoryprod[i].code << endl;
                productfile.clear();
            }
        }
        productfile << "\n";

        // Save canned&jarredgoods 

        if (!(productfile << canned.categoryname << "\n")) {
            cerr << "ERROR: Failed to write category name!" << endl;
            productfile.clear();  // Reset error flags
        }
        for (int i = 0; i < productsPerCategory && canned.categoryprod[i].code != 0; i++) {
            productfile << canned.categoryprod[i].code << " "
                << canned.categoryprod[i].name << " "
                << canned.categoryprod[i].prodcategoryname << " "
                << canned.categoryprod[i].quantity << " "
                << canned.categoryprod[i].productiondate.day << " "
                << canned.categoryprod[i].productiondate.month << " "
                << canned.categoryprod[i].productiondate.year << " "
                << canned.categoryprod[i].expirationdate.day << " "
                << canned.categoryprod[i].expirationdate.month << " "
                << canned.categoryprod[i].expirationdate.year << " "
                << canned.categoryprod[i].price << "\n";
            if (productfile.fail()) {
                cerr << "ERROR: Failed to write product " << canned.categoryprod[i].code << endl;
                productfile.clear();
            }
        }
        productfile << "\n";

        // Save cleaningproducts  

        if (!(productfile << cleaning.categoryname << "\n")) {
            cerr << "ERROR: Failed to write category name!" << endl;
            productfile.clear();  // Reset error flags
        }
        for (int i = 0; i < productsPerCategory && cleaning.categoryprod[i].code != 0; i++) {
            productfile << cleaning.categoryprod[i].code << " "
                << cleaning.categoryprod[i].name << " "
                << cleaning.categoryprod[i].prodcategoryname << " "
                << cleaning.categoryprod[i].quantity << " "
                << cleaning.categoryprod[i].productiondate.day << " "
                << cleaning.categoryprod[i].productiondate.month << " "
                << cleaning.categoryprod[i].productiondate.year << " "
                << cleaning.categoryprod[i].expirationdate.day << " "
                << cleaning.categoryprod[i].expirationdate.month << " "
                << cleaning.categoryprod[i].expirationdate.year << " "
                << cleaning.categoryprod[i].price << "\n";

            if (productfile.fail()) {
                cerr << "ERROR: Failed to write product " << cleaning.categoryprod[i].code << endl;
                productfile.clear();
            }
        }
        productfile << "\n";

        //save newproducts
        if (!(productfile << newProducts.categoryname << "\n")) {
            cerr << "ERROR: Failed to write category name!" << endl;
            productfile.clear();  // Reset error flags
        }
        for (int i = 0; i < productsPerCategory && newProducts.categoryprod[i].code != 0; i++) {
            productfile << newProducts.categoryprod[i].code << " "
                << newProducts.categoryprod[i].name << " "
                << newProducts.categoryprod[i].prodcategoryname << " "
                << newProducts.categoryprod[i].quantity << " "
                << newProducts.categoryprod[i].productiondate.day << " "
                << newProducts.categoryprod[i].productiondate.month << " "
                << newProducts.categoryprod[i].productiondate.year << " "
                << newProducts.categoryprod[i].expirationdate.day << " "
                << newProducts.categoryprod[i].expirationdate.month << " "
                << newProducts.categoryprod[i].expirationdate.year << " "
                << newProducts.categoryprod[i].price << "\n";

            if (productfile.fail()) {
                cerr << "ERROR: Failed to write product " << newProducts.categoryprod[i].code << endl;
                productfile.clear();
            }
        }
        productfile << "\n";

        productfile.close();
        cout << "Product categories saved successfully!" << endl;
    }
}
// Function to save all products to file
void SaveAllProducts()
{
    ofstream allproductsfile("D:\\final sp project\\data files\\allproductsdatawithoutcategory.txt");
    if (!allproductsfile.is_open()) {
        cerr << "ERROR: Could not open all products file for writing!" << endl;
    }
    else {
        for (int i = 0; i < productNum && allproductsdata[i].code != 0; i++) {
            allproductsfile
                << allproductsdata[i].code << " "
                << allproductsdata[i].name << " "
                << allproductsdata[i].prodcategoryname << " "
                << allproductsdata[i].quantity << " "
                << allproductsdata[i].productiondate.day << " "
                << allproductsdata[i].productiondate.month << " "
                << allproductsdata[i].productiondate.year << " "
                << allproductsdata[i].expirationdate.day << " "
                << allproductsdata[i].expirationdate.month << " "
                << allproductsdata[i].expirationdate.year << " "
                << allproductsdata[i].price << "\n";


            if (allproductsfile.fail()) {
                cerr << "ERROR: Failed to write product " << allproductsdata[i].code << endl;
                allproductsfile.clear();
            }
        }
        allproductsfile.close();
        cout << "All products data saved successfully!" << endl;
    }
}

// Function to save orders to file
void SaveOrders() {
    ofstream orderfile("D:\\final sp project\\data files\\ordersdatafile.txt");
    if (!orderfile.is_open()) {
        cerr << "ERROR: Could not open orders file for writing!" << endl;
        return;
    }

    for (int i = 0; i < orderCount; i++) {
        // Write order header info
        orderfile << allOrders[i].customerid << " "
            << allOrders[i].orderId << " "
            << allOrders[i].productcount << " "
            << allOrders[i].totalprice << " ";

        // Write products in this order
        for (int j = 0; j < allOrders[i].productcount; j++) {
            orderfile << allOrders[i].listOfProducts[j].code << " "
                << allOrders[i].listOfProducts[j].name << " "
                << allOrders[i].listOfProducts[j].productiondate.day << " "
                << allOrders[i].listOfProducts[j].productiondate.month << " "
                << allOrders[i].listOfProducts[j].productiondate.year << " "
                << allOrders[i].listOfProducts[j].expirationdate.day << " "
                << allOrders[i].listOfProducts[j].expirationdate.month << " "
                << allOrders[i].listOfProducts[j].expirationdate.year << " "
                << allOrders[i].listOfProducts[j].price << " "
                << allOrders[i].quantity[j] << " ";
        }
        orderfile << "\n";
    }

    orderfile.close();
    cout << "Orders data saved successfully!(" << orderCount << " orders)" << endl;
}

// Function to load all data from files
void readdata() {
    OpenCustomerData();
    OpenCategoryProducts();
    OpenAllProducts();
    OpenOrders();

}

// Function to save all data to files
void savedata() {
    SaveCustomerData();//fatma
    SaveCategoryProducts();//fatma
    SaveAllProducts();//fatma
    SaveOrders();//zeyad
}



//******** admin functions ********//

// Function for admin login
bool adminLogin()
{
    cout << "\n============================================\n";
    cout << "          Admin Login\n";
    cout << "============================================\n";
    string username, password;
    cout << "Enter admin username: ";
    cin >> username;
    cout << "Enter admin password: ";
    cin >> password;
    if (username == "admin" && password == "1234")
    {
        cout << "\n============================================\n";
        cout << "Login successful! Welcome, Admin!\n";
        cout << "============================================\n";
        system("pause");
        return true;
    }
    else
    {
        cout << "\nLogin failed! Incorrect username or password.\n";
        cout << "--------------------------------------------\n";

        system("pause");
        return false;

    }
}

// Function to search for a product by name
void searchProduct()
{
    clearscren();
    cout << "\n============================================\n";
    cout << "          Search for a Product\n";
    cout << "============================================\n";
    string searchName;
    bool found = false;

    cout << "Enter the product name to search: ";
    cin >> searchName;

    for (int i = 0; i < productNum; i++)
    {
        if (allproductsdata[i].name == searchName)
        {
            cout << "Product found:\n";
            cout << "Code:" << allproductsdata[i].code
                << "\nName: " << allproductsdata[i].name
                << "\nPrice: " << allproductsdata[i].price
                << "\nQuantity: " << allproductsdata[i].quantity << endl;
            found = true;
            break;
        }
    }
    if (!found)
    {
        cout << "Product not found.\n";
    }

    system("pause");
}

// Function to delete a product
void deleteProduct()
{
    clearscren();
    cout << "\n============================================\n";
    cout << "          Delete a Product\n";
    cout << "============================================\n";
    viewallproducts();

    int index;
    cout << "Enter the product code to delete: ";
    cin >> index;
    index--;

    if (index >= 0 && index < productNum)
    {

        for (int i = index; i < productNum - 1; i++)
        {
            allproductsdata[i] = allproductsdata[i + 1];
            if (allproductsdata[i].code > 0)
                allproductsdata[i].code--;

        }
        productNum--;

        cout << "\n============================================\n";
        cout << "Product deleted successfully!\n";
        cout << "============================================\n";
    }
    else
    {
        cout << "Invalid product code!\n";
    }
    apllyChangesToCategories();
    system("pause");
}

// Function to edit a product
void editProduct()
{
    clearscren();
    cout << "\n============================================\n";
    cout << "          Edit a Product\n";
    cout << "============================================\n";
    viewallproducts();

    int index, choice;
    cout << "Enter the product code to edit: ";
    cin >> index;
    index--;
    while (true)
    {
        clearscren();
        cout << "\n============================================\n";
        cout << "          Editing Product: " << allproductsdata[index].name << "\n";
        cout << "============================================\n";
        cout << "1. Edit Name\n";
        cout << "2. Edit Price\n";
        cout << "3. Edit Quantity\n";
        cout << "4. Edit Production Date\n";
        cout << "5. Edit Expiration Date\n";
        cout << "6. Exit Editing\n";
        cout << "--------------------------------------------\n";
        cout << "Enter your choice (1-5): ";

        cin >> choice;
        if (index >= 0 && index < productNum)
        {
            switch (choice)
            {
            case 1:
                cout << "Enter new product name: ";
                cin >> allproductsdata[index].name;
                cout << "Name updated successfully.\n";
                system("pause");
                break;
            case 2:
                cout << "Enter new product price: ";
                cin >> allproductsdata[index].price;
                cout << "Price updated successfully.\n";
                system("pause");
                break;
            case 3:
                cout << "Enter new product quantity: ";
                cin >> allproductsdata[index].quantity;
                cout << "Quantity updated successfully.\n";
                system("pause");
                break;
            case 4:
                cout << "Enter new product production date:\n ";
                cout << "~Day:";
                cin >> allproductsdata[index].productiondate.day;
                cout << "~month:";
                cin >> allproductsdata[index].productiondate.month;
                cout << "~year:";
                cin >> allproductsdata[index].productiondate.year;
                cout << "Production date updated successfully.\n";
                system("pause");
                break;
            case 5:
                cout << "Enter new product expiration date:\n ";
                cout << "~Day:";
                cin >> allproductsdata[index].expirationdate.day;
                cout << "~month:";
                cin >> allproductsdata[index].expirationdate.month;
                cout << "~year:";
                cin >> allproductsdata[index].expirationdate.year;
                cout << "Expiration date updated successfully.\n";
                system("pause");
                break;

            case 6:
                cout << "\============================================\n";
                cout << "~Exit Editing\n""Product updated successfully.\n";
                cout << "============================================\n";
                return;
            default:
                cout << "Invaled choice!" << endl;
                break;

            }
        }
        else
        {
            cout << "Invalid product number.\n";
        }

    }
    apllyChangesToCategories();
    system("pause");
}

// Function to add a new product
void addProduct()
{

    clearscren();
    cout << "\n============================================\n";
    cout << "          Add a New Product\n";
    cout << "============================================\n";
    int code = 0;
    int emptyIndex = -1;
    int ans;

    for (int i = 0; i < maxNumOfProductsInOrder; i++) {
        if (allproductsdata[i].code == 0) {
            emptyIndex = i;
            code = i + 1;
            break;
        }
    }

    if (emptyIndex == -1) {
        cout << "Cannot register new product - database is full!" << endl;
        return;
    }

    cout << "Enter product information:\n";
    cout << "--------------------------------------------\n";
    cout << "in which category you want to add product\n";
    cout << "1. Legumes\n";
    cout << "2. Rice\n";
    cout << "3. Fish\n";
    cout << "4. Sauces\n";
    cout << "5. Sweets\n";
    cout << "6. Canned Food\n";
    cout << "7. Cleaning Products\n";
    cout << "8. New Products\n";
    cout << "--------------------------------------------\n";
    cout << "Enter your choice (1-8): ";
    cin >> ans;
    switch (ans)
    {
    case 1:
        allproductsdata[emptyIndex].prodcategoryname = "legumes";
        break;

    case 2:
        allproductsdata[emptyIndex].prodcategoryname = "rice";
        break;

    case 3:
        allproductsdata[emptyIndex].prodcategoryname = "fish";
        break;

    case 4:
        allproductsdata[emptyIndex].prodcategoryname = "sauces";
        break;

    case 5:
        allproductsdata[emptyIndex].prodcategoryname = "sweets";
        break;

    case 6:
        allproductsdata[emptyIndex].prodcategoryname = "canned";
        break;

    case 7:
        allproductsdata[emptyIndex].prodcategoryname = "cleaning";
        break;

    case 8:
    {//view new products 
        allproductsdata[emptyIndex].prodcategoryname = "newproducts";
        break;
    }
    default:
        cout << "Invalid choice! Please select a number from 1 to 8.\n";
        return;

    }

    cout << "Enter product name: ";
    cin >> allproductsdata[emptyIndex].name;

    cout << "Enter product price: ";
    cin >> allproductsdata[emptyIndex].price;

    cout << "Enter product quantity: ";
    cin >> allproductsdata[emptyIndex].quantity;


    allproductsdata[emptyIndex].code = code;

    cout << "Enter new product production date:\n ";
    cout << "~Day:";
    cin >> allproductsdata[emptyIndex].productiondate.day;
    cout << "~month:";
    cin >> allproductsdata[emptyIndex].productiondate.month;
    cout << "~year:";
    cin >> allproductsdata[emptyIndex].productiondate.year;

    cout << "Enter new product expiration date:\n ";
    cout << "~Day:";
    cin >> allproductsdata[emptyIndex].expirationdate.day;
    cout << "~month:";
    cin >> allproductsdata[emptyIndex].expirationdate.month;
    cout << "~year:";
    cin >> allproductsdata[emptyIndex].expirationdate.year;

    productNum++;


    cout << "\n============================================\n";
    cout << "Product added successfully! (Code: " << code << ")\n";
    cout << "============================================\n";
    apllyChangesToCategories();
    system("pause");
}

// Function to display admin menu
void adminMenu()
{

    int choice;
    do
    {
        clearscren();
        cout << "\n============================================\n";
        cout << "          Admin Control Panel\n";
        cout << "============================================\n";
        cout << "Available Actions:\n";
        cout << "1. View All Products\n";
        cout << "2. Add New Product\n";
        cout << "3. Edit Product Details\n";
        cout << "4. Delete Product\n";
        cout << "5. Search for Product\n";
        cout << "6. Generate Sales Report\n";
        cout << "7. View Products Nearing Expiry\n";
        cout << "8. Restock Product Inventory\n";
        cout << "9. View Low Stock Products\n";
        cout << "10. Search for customer\n";
        cout << "11. View All Customers\n";
        cout << "12. Delete Customer\n";
        cout << "13. orders Statistics\n";
        cout << "14. Exit to Main Menu\n";
        cout << "--------------------------------------------\n";
        cout << "Enter your choice (1-12): ";
        cin >> choice;

        switch (choice)
        {
        case 1:
            clearscren();
            viewallproducts();
            system("pause");

            break;
        case 2:
            addProduct();
            break;
        case 3:
            editProduct();
            break;
        case 4:
            deleteProduct();
            break;
        case 5:
            searchProduct();
            break;
        case 6:
            salesreport();
            break;
        case 7:
            nearExpiryReport();
            break;
        case 8:
            restockProduct();
            break;
        case 9:
            lessThanQuantity();
            break;
        case 10:
            CustmerSearch();
            break;
        case 11:
            viewAllCustomers();
            break;
        case 12:
            deleteCustomer();
            break;
        case 13:
            ordersStatistics();
            break;
        case 14:
            cout << "Are you sure you want to exit? (Y/N): ";
            char confirm;
            cin >> confirm;
            if (confirm == 'Y' || confirm == 'y') {
                return;
            }
            break;
        default:
            cout << "Invalid choice. Try again.\n";
        }

    } while (true);

}

// Function to clear the screen
void clearscren() {
    system("cls");
    cout << "\n\t\t\t\t=================================";
    cout << "\n\t\t\t\t    ONLINE SUPERMARKET SYSTEM";
    cout << "\n\t\t\t\t=================================\n\n\n";
}

// Function to generate sales report
void salesreport() {
    clearscren();
    cout << "\n============================================\n";
    cout << "          Sales Report\n";
    cout << "============================================\n";
    double totalRevenue = 0.0;
    int total_num_of_products = 0;
    for (int i = 0; i < orderCount; i++)
    {
        totalRevenue += allOrders[i].totalprice;
        for (int j = 0;j < allOrders[i].productcount;j++)
        {
            total_num_of_products += allOrders[i].quantity[j];
        }
    }
    cout << "Total Products Sold" << ": " << total_num_of_products << "\n";
    cout << "Total Revenue : " << totalRevenue << " EGP\n";
    system("pause");
}

// Function to report products nearing expiry
void nearExpiryReport() {
    clearscren();
    cout << "\n============================================\n";
    cout << "          Products Nearing Expiry\n";
    cout << "============================================\n";
    int currentDay, currentMonth, currentYear;
    cout << "Enter current date : ";

    cout << "~Day : "; cin >> currentDay;
    cout << "Month : "; cin >> currentMonth;
    cout << "Year : "; cin >> currentYear;

    int  Expirlimt = 30;
    bool found = false;

    cout << "\nProducts Nearing Expiry within " << Expirlimt << " days:\n";
    cout << left
        << setw(10) << "Code"
        << setw(25) << "Name"
        << setw(15) << "Expiration Date" << "\n";
    cout << "--------------------------------------------\n";

    for (int i = 0; i < productNum; i++) {
        if (allproductsdata[i].code != 0) {
            int expDay = allproductsdata[i].expirationdate.day;
            int expMonth = allproductsdata[i].expirationdate.month;
            int expYear = allproductsdata[i].expirationdate.year;

            // calculate rimaning days
            int daysRemaining = (expYear - currentYear) * 365 +
                (expMonth - currentMonth) * 30 +
                (expDay - currentDay);

            if (daysRemaining < Expirlimt && daysRemaining > 0) {
                cout << setw(10) << allproductsdata[i].code
                    << setw(25) << allproductsdata[i].name
                    << setw(15) << (to_string(expDay) + "/" + to_string(expMonth) + "/" + to_string(expYear));
                cout << "\n";
                found = true;
            }
        }
    }

    if (!found) {
        cout << "No products are nearing expiry.\n";
    }
    cout << "============================================\n";
    system("pause");
}

// Function to restock a product
void restockProduct() {
    clearscren();
    cout << "\n============================================\n";
    cout << "          Restock Product\n";
    cout << "============================================\n";
    viewallproducts();
    int productCode, restockQuantity;
    cout << "Enter product code to restock: ";
    cin >> productCode;
    cout << "Enter quantity to add: ";
    cin >> restockQuantity;

    for (int i = 0; i < productNum; i++) {
        if (allproductsdata[i].code == productCode) {
            allproductsdata[i].quantity += restockQuantity;
            cout << "\n============================================\n";
            cout << "Product " << allproductsdata[i].name << " restocked successfully!\n";
            cout << "New quantity: " << allproductsdata[i].quantity << "\n";
            cout << "============================================\n";
            system("pause");
            return;
        }
    }
    cout << "Product not found!" << endl;
    apllyChangesToCategories();
    system("pause");
}

// Function to list low stock products
void lessThanQuantity() {
    clearscren();
    cout << "\n============================================\n";
    cout << "          Low Stock Products\n";
    cout << "============================================\n";


    int quantity;
    cout << "Enter quantity to view products have quantity less than it!";
    cin >> quantity;
    bool found = false;

    cout << left
        << setw(5) << "Code"
        << setw(20) << "Product Name"
        << setw(10) << "Price"
        << setw(10) << "Quantity" << endl;
    cout << "----------------------------------------------------" << endl;
    for (int i = 0; i < productNum; i++) {
        if (allproductsdata[i].quantity < quantity) {
            if (allproductsdata[i].code == 0)
                break;
            cout << left
                << setw(5) << allproductsdata[i].code
                << setw(20) << allproductsdata[i].name
                << setw(10) << allproductsdata[i].price
                << setw(10) << allproductsdata[i].quantity << endl;
            found = true;

        }
    }
    if (!found) {
        cout << "No products have stock below " << quantity << ".\n";
    }
    cout << "============================================\n";
    system("pause");
}

// Function to view all customers
void viewAllCustomers()
{
    clearscren();
    cout << "\n============================================\n";
    cout << "          All Registered Customers\n";
    cout << "============================================\n";

    for (int i = 0; i < customerNumber; i++)
    {
        if (custmersdata[i].id != 0)
        {
            cout << "ID: " << custmersdata[i].id << endl;
            cout << "Name: " << custmersdata[i].name << endl;
            cout << "Phone number : " << custmersdata[i].phonenumber << endl;
            cout << "Location: " << custmersdata[i].location << endl;
            cout << "--------------------------------------------\n";
        }

    }
    cout << "============================================\n";
    system("pause");
}

// Function to delete a customer
void deleteCustomer()
{
    clearscren();
    cout << "\n============================================\n";
    cout << "          Delete a Customer\n";
    cout << "============================================\n";
    viewAllCustomers();
    int chosenCustomer;
    bool customerFound = false;
    cout << "Enter the Customer ID to delete: ";
    cin >> chosenCustomer;
    for (int i = 0; i < customerNumber; i++)
    {
        if (custmersdata[i].id == chosenCustomer)
        {
            custmersdata[i].id = 0;
            custmersdata[i].name = "";
            custmersdata[i].phonenumber = "";
            custmersdata[i].location = "";
            customerFound = true;
            break;
        }

    }
    if (!customerFound)
    {
        cout << "Invalid customer id" << endl;
        return;
    }

    cout << "\n============================================\n";
    cout << "Customer ID " << chosenCustomer << " deleted successfully!\n";
    cout << "============================================\n";
    system("pause");
}

// Function to display order statistics for all customers
void ordersStatistics() {
    clearscren();
    cout << "\n============================================\n";
    cout << "          Orders Statistics\n";
    cout << "============================================\n";
    cout << "Total Orders: " << orderCount << "\n";

    cout << "\nOrders per Customer:\n";
    cout << left << setw(10) << "ID" << setw(20) << "Name" << setw(10) << "Orders\n";
    cout << "--------------------------------------------\n";

    for (int i = 0; i < customerNumber; i++) {
        if (custmersdata[i].id != 0) {
            int orderCountPerCustomer = 0;
            for (int j = 0; j < orderCount; j++) {
                if (allOrders[j].customerid == custmersdata[i].id) {
                    orderCountPerCustomer++;
                }
            }
            if (orderCountPerCustomer > 0) {
                cout << setw(10) << custmersdata[i].id
                    << setw(20) << custmersdata[i].name
                    << setw(10) << orderCountPerCustomer << "\n";
            }
        }
    }
    cout << "============================================\n";
    system("pause");
}

//function help admin to search for users
void CustmerSearch() {
    clearscren();
    int id;
    string name;
    int ans;
    char answer;
    cout << "---------------------------------------------" << endl;
    cout << "How do you search for a customer ?\n";
    cout << "1. By name \n";
    cout << "2. By id \n";
    cout << "---------------------------------------------" << endl;
    cout << "~Enter your choice : ";
    cin >> ans;
    switch (ans) {
    case 1:
        cout << "-Enter the name : ";
        cin >> name;

        for (int i = 0;i < customerNumber;i++) {

            if (name == custmersdata[i].name) {
                cout << "---------------------------------------------\n";
                cout << "             custmer data \n";
                cout << "---------------------------------------------\n";
                cout << "\n~Id : " << custmersdata[i].id;
                cout << "\n~Name : " << custmersdata[i].name;
                cout << "\n~Phone Number : " << custmersdata[i].phonenumber;
                cout << "\n~Location : " << custmersdata[i].location;
                cout << "\n---------------------------------------------\n";
                loginId = custmersdata[i].id;
                break;
            }

        }
        cout << "Do you want to display customer orders?(y/n) : ";
        cin >> answer;
        if (answer == 'y' || answer == 'Y') {

            viewAllOrders();
        }
        else if (answer == 'n' || answer == 'N')
            break;
        else
            cout << "Invalid choice" << endl;
        break;
    case 2:
        cout << "-Enter the id : ";
        cin >> id;

        for (int i = 0;i < customerNumber;i++) {
            if (id == custmersdata[i].id) {
                cout << "---------------------------------------------\n";
                cout << "             custmer data \n";
                cout << "---------------------------------------------\n";
                cout << "\n~Id : " << custmersdata[i].id;
                cout << "\n~Name : " << custmersdata[i].name;
                cout << "\n~Phone Number : " << custmersdata[i].phonenumber;
                cout << "\n~Location : " << custmersdata[i].location;
                cout << "\n---------------------------------------------\n";
                loginId = custmersdata[i].id;
                break;
            }

        }
        cout << "Do you want to display customer orders?(y/n) : ";
        cin >> answer;
        if (answer == 'y' || answer == 'Y') {

            viewAllOrders();
        }
        else if (answer == 'n' || answer == 'N')
            break;
        else
            cout << "Invalid choice" << endl;
        break;
    default:
        cout << "Invalid choice ";
    }
    system("pause");

}