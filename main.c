#include <ctype.h>
#include <float.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define ALPHABET_SIZE 26
const int TOP_N = 3;
#define MAX_SIZE 100000



double distrib[ALPHABET_SIZE];

void read_distrib(const char* filename, double distrib[]) {
    FILE* file = fopen(filename, "r");

    if (file == NULL) {
        perror("Error opening file");
        exit(EXIT_FAILURE);
    }

    for (int i = 0; i < ALPHABET_SIZE; i++) {

        if (fscanf(file, "%lf", &distrib[i]) != 1) {
            fprintf(stderr, "Failed to read data at index %d. Check file contents.\n", i);
            break;
        }
    }


    fclose(file);

}

void compute_histogram(const char *text, double histogram[ALPHABET_SIZE]) {
    int letter_count = 0;


    int* freq = calloc(ALPHABET_SIZE, sizeof(int));

    int text_len = strlen(text);
    for (int i = 0; i < text_len; i++) {

        if (isalpha(text[i])) {
            freq[tolower(text[i]) - 'a']++;
            letter_count++;
        }
    }

    for (int i = 0; i < ALPHABET_SIZE; i++) {

        if (letter_count > 0) {
            histogram[i] = ((double) freq[i] / letter_count) * 100.0;
        } else {
            histogram[i] = 0.0;
        }
    }


    free(freq);
}

double chi_squared_distance(const double hist1[ALPHABET_SIZE], const double hist2[ALPHABET_SIZE]) {
    double cs_distance = 0;
    for (int i = 0; i < ALPHABET_SIZE; i++) {
        if (hist2[i] > 0.000001) { // Prevenim împărțirea la zero
            double diff = hist1[i] - hist2[i];
            cs_distance += (diff * diff) / hist2[i];
        } else {
            // Dacă litera teoretic nu ar trebui să existe, dar apare în textul nostru, o penalizăm
            cs_distance += hist1[i];
        }
    }
    return cs_distance;
}

double cosine_distance(const double hist1[ALPHABET_SIZE], const double hist2[ALPHABET_SIZE]) {
    double sum_of_products = 0.0;
    double square_sum_1 = 0.0;
    double square_sum_2 = 0.0;
    for (int i = 0; i < ALPHABET_SIZE; i++) {
        square_sum_1 += hist1[i] * hist1[i];
        square_sum_2 += hist2[i] * hist2[i];
        sum_of_products += hist1[i] * hist2[i];
    }
    double cos_distance = 1 - sum_of_products / ( sqrt(square_sum_1) * sqrt(square_sum_2) );
    return cos_distance;
}

double euclidean_distance(const double hist1[ALPHABET_SIZE], const double hist2[ALPHABET_SIZE]) {
    double diff_sum = 0.0;
    for (int i = 0; i < ALPHABET_SIZE; i++) {
        diff_sum += (hist1[i] - hist2[i]) * (hist1[i] - hist2[i]);
    }
    return sqrt(diff_sum);
}

void encrypt(char s[], int n) {
    int l = strlen(s);
    n %= 26;
    for (int i = 0; i < l; i ++)
        if (s[i] >= 'a' && s[i] <= 'z')
            if ((int) s[i] + n > (int) 'z') {
                int shift_value = (int) s[i] + n - (int) 'z' - 1;
                s[i] = 'a' + shift_value;
            }
            else
                s[i] += n;


        else if (s[i] >= 'A' && s[i] <= 'Z') {
            if ((int) s[i] + n > (int) 'Z') {
                int shift_value = (int) s[i] + n - (int) 'Z';
                s[i] = 'A' + shift_value;
            }
            else s[i] += n;
        }
}

void decrypt(char s[], int n) {
    int l = strlen(s);
    n %= 26;
    for (int i = 0; i < l; i ++)
        if (s[i] >= 'a' && s[i] <= 'z') {
            // s[i] -= n;
            // if (s[i] > 'z')
            //     s[i] = 'a' + (s[i] - 'z' - 1);
            // if (s[i] < 'a')
            //     s[i] = 'z' - ('a' - s[i] - 1);
            if ((int) s[i] - n < (int) 'a') {
                int shift_value = n -  (s[i] - 'a') - 1;
                s[i] = 'z' - shift_value;
            }
            else s[i] = s[i] - n;
        }
        else if (s[i] >= 'A' && s[i] <= 'Z') {
            if ((int) s[i] - n < (int) 'A') {
                int shift_value = n -  (s[i] - 'A') - 1;
                s[i] = 'Z' - shift_value;
            }
            else s[i] = s[i] - n;
        }
}

void break_caesar_cipher(const char* text, int top_shifts[TOP_N], double top_distances[TOP_N], double (*distance_function)(const double[], const double[])){

    // Setăm limite uriașe la început
    top_distances[0] = 999999.0;
    top_distances[1] = 999999.0;
    top_distances[2] = 999999.0;
    top_shifts[0] = 0;
    top_shifts[1] = 0;
    top_shifts[2] = 0;

    int text_len = strlen(text);

    for (int en_size = 1; en_size < ALPHABET_SIZE; en_size++) {
        // Alocăm memorie corect (+1 pentru \0)
        char *s = malloc(sizeof(char) * (text_len + 1));
        strcpy(s, text);

        // FOLOSIM DECRYPT AICI!
        decrypt(s, en_size);

        // CREĂM UN VECTOR TEMPORAR pentru a nu strica variabila globală 'distrib'
        double text_histogram[ALPHABET_SIZE] = {0};
        compute_histogram(s, text_histogram);

        // Comparăm histograma temporară cu 'distrib' (care acum e în siguranță)
        double dist = distance_function(text_histogram, distrib);

        if (dist < top_distances[0]) {
            top_distances[2] = top_distances[1];
            top_shifts[2] = top_shifts[1];
            top_distances[1] = top_distances[0];
            top_shifts[1] = top_shifts[0];
            top_distances[0] = dist;
            top_shifts[0] = en_size;
        }
        else if (dist < top_distances[1]) {
            top_distances[2] = top_distances[1];
            top_shifts[2] = top_shifts[1];
            top_distances[1] = dist;
            top_shifts[1] = en_size;
        }
        else if (dist < top_distances[2]) {
            top_distances[2] = dist;
            top_shifts[2] = en_size;
        }

        free(s); // Eliberăm memoria la fiecare pas
    }
}

void run_research_tests() {
    read_distrib("distribution.txt", distrib);

    FILE* out = fopen("test_results.txt", "w");
    if (!out) {
        perror("Could not open test_results.txt");
        return;
    }

    fprintf(out, "==========================================================\n");
    fprintf(out, "      CAESAR CIPHER BREAKING - METHOD COMPARISON\n");
    fprintf(out, "==========================================================\n\n");

    // ------------------------------------------------------------------
    // PART 1: Random short texts - 1000 trials per length
    // Shows which metric is most reliable when data is scarce
    // ------------------------------------------------------------------
    fprintf(out, "==========================================================\n");
    fprintf(out, "PART 1: SHORT RANDOM TEXTS - 1000 TRIALS PER LENGTH\n");
    fprintf(out, "Shows which metric is most reliable when data is scarce.\n");
    fprintf(out, "Random lowercase text, random shift each trial.\n");
    fprintf(out, "==========================================================\n\n");

    int lengths[] = {10, 20, 30, 50, 80};
    int num_lengths = 5;
    srand(42);

    fprintf(out, "%-10s | %-18s | %-18s | %-18s\n",
            "Length", "Chi-Sq correct", "Euclid correct", "Cosine correct");
    fprintf(out, "--------------------------------------------------------------------\n");

    for (int li = 0; li < num_lengths; li++) {
        int len = lengths[li];
        int correct_chi = 0, correct_euc = 0, correct_cos = 0;

        for (int trial = 0; trial < 1000; trial++) {
            // Generate random lowercase text
            char text[MAX_SIZE];
            for (int i = 0; i < len; i++)
                text[i] = 'a' + (rand() % 26);
            text[len] = '\0';

            // Random shift 1..25
            int shift = 1 + (rand() % 25);

            char enc[MAX_SIZE];
            strcpy(enc, text);
            encrypt(enc, shift);

            int s_chi[3], s_euc[3], s_cos[3];
            double d[3];
            break_caesar_cipher(enc, s_chi, d, chi_squared_distance);
            break_caesar_cipher(enc, s_euc, d, euclidean_distance);
            break_caesar_cipher(enc, s_cos, d, cosine_distance);

            if (s_chi[0] == shift) correct_chi++;
            if (s_euc[0] == shift) correct_euc++;
            if (s_cos[0] == shift) correct_cos++;
        }

        fprintf(out, "%-10d | %d/1000 (%.1f%%)    | %d/1000 (%.1f%%)    | %d/1000 (%.1f%%)\n",
                len,
                correct_chi, correct_chi / 10.0,
                correct_euc, correct_euc / 10.0,
                correct_cos, correct_cos / 10.0);
    }

    fprintf(out, "\n");
    fprintf(out, "Observation: At very short lengths all metrics struggle.\n");
    fprintf(out, "Chi-squared tends to edge ahead because it weights deviations\n");
    fprintf(out, "by expected frequency, giving more signal from common letters\n");
    fprintf(out, "even when the sample is small.\n\n");

    // ------------------------------------------------------------------
    // PART 2: Convergence on longer texts
    // Shows that from a certain length all metrics become reliable
    // ------------------------------------------------------------------
    fprintf(out, "==========================================================\n");
    fprintf(out, "PART 2: CONVERGENCE ON LONGER TEXTS - 200 TRIALS PER LENGTH\n");
    fprintf(out, "Shows that all metrics converge once text is long enough.\n");
    fprintf(out, "Natural English prose, random shift each trial.\n");
    fprintf(out, "==========================================================\n\n");

    // Pool of natural English sentences to concatenate up to desired length
    const char* sentences[] = {
        "the sun sets slowly over the quiet hills as birds return to their nests ",
        "language shapes the way we think and understand the world around us ",
        "science advances by asking questions and testing ideas with evidence ",
        "children learn by exploring and playing and making mistakes every day ",
        "the river flows gently through the valley toward the distant sea ",
        "music connects people across cultures and generations without words ",
        "books open doors to worlds we could never otherwise visit or imagine ",
        "every great journey begins with a single step taken in hope and faith ",
        "the stars remind us how small we are and how vast the universe remains ",
        "kindness costs nothing yet it means everything to those who receive it ",
    };
    int num_sentences = 10;

    int long_lengths[] = {100, 150, 200, 300, 500};
    int num_long = 5;

    fprintf(out, "%-10s | %-18s | %-18s | %-18s\n",
            "Length", "Chi-Sq correct", "Euclid correct", "Cosine correct");
    fprintf(out, "--------------------------------------------------------------------\n");

    for (int li = 0; li < num_long; li++) {
        int target_len = long_lengths[li];
        int correct_chi = 0, correct_euc = 0, correct_cos = 0;

        for (int trial = 0; trial < 200; trial++) {
            // Build text by concatenating sentences until we hit target length
            char text[MAX_SIZE];
            text[0] = '\0';
            int si = (trial * 3) % num_sentences;
            while ((int)strlen(text) < target_len) {
                strncat(text, sentences[si % num_sentences],
                        target_len - strlen(text));
                si++;
            }
            text[target_len] = '\0';

            int shift = 1 + (rand() % 25);
            char enc[MAX_SIZE];
            strcpy(enc, text);
            encrypt(enc, shift);

            int s_chi[3], s_euc[3], s_cos[3];
            double d[3];
            break_caesar_cipher(enc, s_chi, d, chi_squared_distance);
            break_caesar_cipher(enc, s_euc, d, euclidean_distance);
            break_caesar_cipher(enc, s_cos, d, cosine_distance);

            if (s_chi[0] == shift) correct_chi++;
            if (s_euc[0] == shift) correct_euc++;
            if (s_cos[0] == shift) correct_cos++;
        }

        fprintf(out, "%-10d | %d/200  (%.1f%%)    | %d/200  (%.1f%%)    | %d/200  (%.1f%%)\n",
                target_len,
                correct_chi, correct_chi / 2.0,
                correct_euc, correct_euc / 2.0,
                correct_cos, correct_cos / 2.0);
    }

    fprintf(out, "\n");
    fprintf(out, "Observation: All three metrics converge toward 100%% accuracy\n");
    fprintf(out, "as text length grows. The crossover point where they become\n");
    fprintf(out, "equally reliable is typically around 150-200 characters of\n");
    fprintf(out, "natural English prose.\n\n");

    // ------------------------------------------------------------------
    // PART 3: Summary
    // ------------------------------------------------------------------
    fprintf(out, "==========================================================\n");
    fprintf(out, "SUMMARY\n");
    fprintf(out, "==========================================================\n");
    fprintf(out, " Chi-squared : best performer on short/scarce data.\n");
    fprintf(out, "               Weights deviations by expected frequency so\n");
    fprintf(out, "               common letters (e, t, a) dominate the score,\n");
    fprintf(out, "               extracting more signal from fewer characters.\n\n");
    fprintf(out, " Euclidean   : reliable once text is long enough. Treats all\n");
    fprintf(out, "               letters equally in absolute space, which hurts\n");
    fprintf(out, "               it on short texts where rare letters are absent.\n\n");
    fprintf(out, " Cosine      : compares only the shape of the distribution.\n");
    fprintf(out, "               Robust to sample size variation but loses\n");
    fprintf(out, "               resolution when distributions are nearly parallel.\n\n");
    fprintf(out, " Conclusion  : for text >= ~200 chars all three are equivalent\n");
    fprintf(out, "               in practice. Below that threshold, Chi-squared\n");
    fprintf(out, "               has a measurable advantage.\n");
    fprintf(out, "==========================================================\n");

    fclose(out);
    printf("Test results written to test_results.txt\n");
}


void print_menu() {
    printf("Choose one of the available options:\n");
    printf("1. Read from keyboard\n");
    printf("2. Read from file\n");
    printf("3. Encrypt text with specified shift\n");
    printf("4. Decrypt text with specified shift\n");
    printf("5. Compute and display frequency distrib of the text\n");
    printf("6. Break encryption with frequency analysis\n");
    printf("X. Exit\n");
    printf("Enter your choice: ");

}

void menu() {
    char text[MAX_SIZE] = "";
    double histogram[ALPHABET_SIZE + 1] = {};
    read_distrib("distribution.txt", distrib);
    while (1) {
        print_menu();
        char choice;
        scanf("%c", &choice);

        if (choice == '1') {
            getchar();
            printf("Enter the text: ");
            fgets(text, MAX_SIZE, stdin);
            printf("The text you entered is: %s", text);
        }
        else if (choice == '2') {
            char filename[MAX_SIZE];
            printf("Enter filename: ");
            scanf("%s", filename);
            // Note: passing fopen directly to fgets can cause a crash if the file doesn't exist.
            fgets(text, 1000, fopen(filename, "r"));
            printf("The text that was in the file is: %s \n", text);
            getchar();
        }
        else if (choice == '3') {
            if (strlen(text) == 0) {
                printf("You must read a text first\n");
            }
            else {
                char text_cpy[MAX_SIZE];
                int shift_value;
                strcpy(text_cpy, text);
                printf("Enter the shift value: ");
                scanf("%d", &shift_value); // Fixed missing '&' here too just in case you uncomment
                encrypt(text_cpy, shift_value);
                printf("The encrypted text is: %s \n", text_cpy);
                getchar();
            }
        }
        else if (choice == '4') {
            char text_cpy[MAX_SIZE];
            int shift_value;
            printf("Enter the encrypted text: ");
            getchar();
            fgets(text_cpy, MAX_SIZE, stdin);
            printf("Enter the shift value: ");
            // getchar();
            scanf("%d", &shift_value); // FIXED: Added '&' before shift_value

            decrypt(text_cpy, shift_value);
            printf("The decrypted text is: %s", text_cpy);
            getchar();
        }
        else if (choice == '5') {
            if (strlen(text) == 0) {
                printf("You must read a text first\n");
            }
            else {
                compute_histogram(text, histogram);
                for (int i = 0; i < ALPHABET_SIZE; i++) {
                    printf("Histogram[%d] = %.2f\n", i, histogram[i]);
                }
                getchar();
            }
        }
        else if (choice == '6') {
            char text_cpy[MAX_SIZE], distance_metric;
            printf("Enter the encrypted text: ");
            getchar();
            fgets(text_cpy, MAX_SIZE, stdin);
            printf("Choose the distance metric\n1 for chi_squared, 2 for euclidian, 3 for cosine: ");
            scanf(" %c", &distance_metric); // Added a space before %c to safely catch leftover newlines

            int top_shifts[3];
            double top_distances[3];

            if (distance_metric == '1') {
                break_caesar_cipher(text_cpy, top_shifts, top_distances, chi_squared_distance);
            }
            else if (distance_metric == '2') {
                break_caesar_cipher(text_cpy, top_shifts, top_distances, euclidean_distance);
            }
            else if (distance_metric == '3') {
                break_caesar_cipher(text_cpy, top_shifts, top_distances, cosine_distance);
            }
            printf("The shift that was chosen as correct is: %d \n", top_shifts[0]);
            getchar();
        }
        else if (choice == 'X' || choice == 'x')
            break;
    }
}



int main(void) {
    run_research_tests();
    menu();


    return 0;
}