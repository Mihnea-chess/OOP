/**
 * @file caesar_cipher.c
 * @brief Caesar Cipher tool with encryption, decryption and automatic breaking using frequency analysis.
 *
 * This program allows the user to:
 * - Read text from keyboard or file
 * - Encrypt text using Caesar cipher
 * - Decrypt text using a given shift
 * - Display the letter frequency histogram
 * - Break the Caesar cipher using statistical distance methods
 *
 * Distance methods implemented:
 * - Chi-Squared
 * - Euclidean
 * - Cosine similarity
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

#define ALPHABET_SIZE 26
#define MAX_TEXT 10000
#define TOP_N 3


/**
 * @brief Reads the English letter frequency distribution from a file.
 *
 * The file should contain 26 floating-point values representing
 * the frequency of each letter from 'a' to 'z'.
 *
 * @param filename Name of the distribution file
 * @param distribution Array where the distribution values will be stored
 */
void read_distribution(const char *filename, double distribution[ALPHABET_SIZE])
{
    FILE *f = fopen(filename, "r");

    if (f == NULL)
    {
        printf("Error opening distribution file\n");
        exit(1);
    }

    for (int i = 0; i < ALPHABET_SIZE; i++)
        fscanf(f, "%lf", &distribution[i]);

    fclose(f);
}


/**
 * @brief Computes the frequency histogram of letters in a text.
 *
 * Only alphabetic characters are counted. The histogram contains
 * normalized frequencies.
 *
 * @param text Input text
 * @param histogram Array where computed frequencies are stored
 */
void compute_histogram(const char *text, double histogram[ALPHABET_SIZE])
{
    int counts[ALPHABET_SIZE] = {0};
    int total = 0;

    for (int i = 0; text[i] != '\0'; i++)
    {
        char c = tolower(text[i]);

        if (c >= 'a' && c <= 'z')
        {
            counts[c - 'a']++;
            total++;
        }
    }

    for (int i = 0; i < ALPHABET_SIZE; i++)
    {
        if (total > 0)
            histogram[i] = (double)counts[i] / total;
        else
            histogram[i] = 0;
    }
}


/**
 * @brief Computes Chi-Squared distance between two distributions.
 *
 * Used to compare the letter distribution of decrypted text
 * against the expected English distribution.
 *
 * @param hist1 First histogram
 * @param hist2 Second histogram (expected distribution)
 * @return Chi-squared distance
 */
double chi_squared_distance(const double hist1[ALPHABET_SIZE],
                            const double hist2[ALPHABET_SIZE])
{
    double sum = 0;

    for (int i = 0; i < ALPHABET_SIZE; i++)
    {
        if (hist2[i] > 0)
        {
            double diff = hist1[i] - hist2[i];
            sum += (diff * diff) / hist2[i];
        }
    }

    return sum;
}


/**
 * @brief Computes Euclidean distance between two distributions.
 *
 * @param hist1 First histogram
 * @param hist2 Second histogram
 * @return Euclidean distance
 */
double euclidean_distance(const double hist1[ALPHABET_SIZE],
                          const double hist2[ALPHABET_SIZE])
{
    double sum = 0;

    for (int i = 0; i < ALPHABET_SIZE; i++)
    {
        double diff = hist1[i] - hist2[i];
        sum += diff * diff;
    }

    return sqrt(sum);
}


/**
 * @brief Computes cosine distance between two distributions.
 *
 * Cosine distance measures similarity between two frequency vectors.
 *
 * @param hist1 First histogram
 * @param hist2 Second histogram
 * @return Cosine distance
 */
double cosine_distance(const double hist1[ALPHABET_SIZE],
                       const double hist2[ALPHABET_SIZE])
{
    double dot = 0;
    double norm1 = 0;
    double norm2 = 0;

    for (int i = 0; i < ALPHABET_SIZE; i++)
    {
        dot += hist1[i] * hist2[i];
        norm1 += hist1[i] * hist1[i];
        norm2 += hist2[i] * hist2[i];
    }

    return 1 - (dot / (sqrt(norm1) * sqrt(norm2)));
}


/**
 * @brief Encrypts text using the Caesar cipher.
 *
 * Alphabetic characters are shifted by a specified value.
 * Non-alphabetic characters remain unchanged.
 *
 * @param text Input plaintext
 * @param result Output encrypted text
 * @param shift Number of positions to shift
 */
void caesar_encrypt(const char *text, char *result, int shift)
{
    for (int i = 0; text[i] != '\0'; i++)
    {
        char c = text[i];

        if (isalpha(c))
        {
            char base = isupper(c) ? 'A' : 'a';
            result[i] = (c - base + shift) % 26 + base;
        }
        else
            result[i] = c;
    }

    result[strlen(text)] = '\0';
}


/**
 * @brief Decrypts Caesar cipher text.
 *
 * Decryption is performed by applying the inverse shift.
 *
 * @param text Encrypted text
 * @param result Decrypted text
 * @param shift Encryption shift value
 */
void caesar_decrypt(const char *text, char *result, int shift)
{
    caesar_encrypt(text, result, 26 - shift);
}


/**
 * @brief Attempts to break the Caesar cipher automatically.
 *
 * The function tries all 26 possible shifts and compares the
 * resulting frequency histogram with the English language
 * distribution using a chosen distance function.
 *
 * The best candidate shifts (with smallest distance) are stored.
 *
 * @param text Encrypted text
 * @param top_shifts Array storing best shift candidates
 * @param top_distances Corresponding distance values
 * @param distance_function Selected distance metric
 * @param english_dist Expected English letter distribution
 */
void break_caesar_cipher(
    const char *text,
    int top_shifts[TOP_N],
    double top_distances[TOP_N],
    double (*distance_function)(const double[], const double[]),
    double english_dist[ALPHABET_SIZE])
{
    char decrypted[MAX_TEXT];
    double hist[ALPHABET_SIZE];

    for (int i = 0; i < TOP_N; i++)
    {
        top_distances[i] = 1e9;
        top_shifts[i] = -1;
    }

    for (int shift = 0; shift < 26; shift++)
    {
        caesar_decrypt(text, decrypted, shift);

        compute_histogram(decrypted, hist);

        double dist = distance_function(hist, english_dist);

        for (int i = 0; i < TOP_N; i++)
        {
            if (dist < top_distances[i])
            {
                for (int j = TOP_N - 1; j > i; j--)
                {
                    top_distances[j] = top_distances[j - 1];
                    top_shifts[j] = top_shifts[j - 1];
                }

                top_distances[i] = dist;
                top_shifts[i] = shift;
                break;
            }
        }
    }
}


/**
 * @brief Displays the letter frequency histogram.
 *
 * @param hist Histogram array to display
 */
void display_histogram(double hist[ALPHABET_SIZE])
{
    for (int i = 0; i < ALPHABET_SIZE; i++)
    {
        printf("%c : %.4f\n", 'a' + i, hist[i]);
    }
}


/**
 * @brief Reads text from a file.
 *
 * The text is stored in the provided buffer.
 *
 * @param filename File to read
 * @param text Buffer where text will be stored
 */
void read_file(const char *filename, char *text)
{
    FILE *f = fopen(filename, "r");

    if (!f)
    {
        printf("Cannot open file\n");
        return;
    }

    fread(text, 1, MAX_TEXT, f);
    fclose(f);
}


/**
 * @brief Main program providing a menu interface.
 *
 * The user can select different Caesar cipher operations:
 * - input text
 * - encryption
 * - decryption
 * - histogram visualization
 * - automatic cipher breaking
 *
 * @return Program exit status
 */

int main()
{
    char text[MAX_TEXT] = "";
    char result[MAX_TEXT];
    double english_dist[ALPHABET_SIZE];

    read_distribution("distribution.txt", english_dist);

    int choice;

    while (1)
    {
        printf("\n----- Caesar Cipher Tool -----\n");
        printf("1. Read text from keyboard\n");
        printf("2. Read text from file\n");
        printf("3. Encrypt text\n");
        printf("4. Decrypt text\n");
        printf("5. Show frequency histogram\n");
        printf("6. Break Caesar cipher\n");
        printf("0. Exit\n");

        scanf("%d", &choice);
        getchar();

        if (choice == 0)
            break;

        if (choice == 1)
        {
            printf("Enter text:\n");
            fgets(text, MAX_TEXT, stdin);
        }

        else if (choice == 2)
        {
            char filename[100];
            printf("Enter filename:\n");
            scanf("%s", filename);
            read_file(filename, text);
            printf("Text:\n%s\n", text);
        }

        else if (choice == 3)
        {
            int shift;
            printf("Shift:\n");
            scanf("%d", &shift);

            caesar_encrypt(text, result, shift);
            printf("Encrypted text:\n%s\n", result);
        }

        else if (choice == 4)
        {
            int shift;
            printf("Shift:\n");
            scanf("%d", &shift);

            caesar_decrypt(text, result, shift);
            printf("Decrypted text:\n%s\n", result);
        }

        else if (choice == 5)
        {
            double hist[ALPHABET_SIZE];
            compute_histogram(text, hist);
            display_histogram(hist);
        }

        else if (choice == 6)
        {
            int method;

            printf("Choose method:\n");
            printf("1 Chi-Squared\n");
            printf("2 Euclidean\n");
            printf("3 Cosine\n");

            scanf("%d", &method);

            double (*distance_func)(const double[], const double[]);

            if (method == 1)
                distance_func = chi_squared_distance;
            else if (method == 2)
                distance_func = euclidean_distance;
            else
                distance_func = cosine_distance;

            int shifts[TOP_N];
            double distances[TOP_N];

            break_caesar_cipher(text, shifts, distances, distance_func, english_dist);

            printf("\nTop candidate shifts:\n");

            for (int i = 0; i < TOP_N; i++)
            {
                printf("Shift %d  distance %.6f\n", shifts[i], distances[i]);

                caesar_decrypt(text, result, shifts[i]);
                printf("Decryption: %s\n\n", result);
            }
        }
    }

    return 0;
}
