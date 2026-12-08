# Prepare the ERGM PWID catalog for HepCEP model runs.
#
# Verification plan (hepcep_verification/verification_plan.md), Section 8.3, task T3.1;
# decisions 27 (injection intensity) and 28 (ages); findings D36 and D39.
# Injection frequency write-up: hepcep_verification/Daily_injection_intensity/
#   injection_frequency_conversion.md
#
# Steps
#   1. File checks (D39): no missing values; vertex.names equal to the row index; every ZIP
#      code in zones.csv; categorical columns within the accepted values; the four injection
#      frequency categories are the only values of Daily_injection_intensity; edge list
#      without self-loops, duplicate edges or vertices outside the catalog. Stop on failure.
#   2. Rows with Age < Age_Started: Age_Started = Age (decision 28).
#   3. Age = Age + U(0, 1), one draw per row in file order (decision 28). Age_Started stays a
#      whole number.
#   4. Daily_injection_intensity = average injections per day, one value per row (decision 27,
#      2023-02-28 team proposal):
#        "3x/week or less"        2/7
#        ">3 to 6x/week"          5/7
#        "once or twice a day"    1 with probability 0.2, 2 with probability 0.8
#        "more than twice a day"  drawn from the Alter-Ego daily-injector counts, k >= 3
#                                 (fit_injection_frequency_dist.r; daily_injection2.txt)
#      The input category is kept in the appended column Daily_injection_frequency.
#   5. Report per category and age and career summaries; checks of the output file.
#
# Random draws, in this order, after set.seed(seed) with the R 3.6+ default RNG kinds:
#   runif(n) for step 3 (all rows, file order); runif(n3) for category III (file order);
#   sample() for category IV (file order). Nothing else draws.
#
# Columns not changed by steps 2-4 are written as read (all columns are read as text).
# The output keeps the input columns and their order (C++ reads by position).
#
# Usage (from hepcep_model/data):
#   Rscript prepare_ergm_catalog.R [catalog] [edges] [zones] [seed] [output]
# Defaults:
#   ergm_pwid_catalog_may212026.csv ergm_pwid_edges_may282026.csv zones.csv 20261207
#   ergm_pwid_catalog_may212026_hepcep.csv

suppressMessages({
  library(data.table)
  library(digest)
})

args <- commandArgs(trailingOnly = TRUE)
arg <- function(i, default) if (length(args) >= i) args[i] else default
catalog_file <- arg(1, "ergm_pwid_catalog_may212026.csv")
edges_file   <- arg(2, "ergm_pwid_edges_may282026.csv")
zones_file   <- arg(3, "zones.csv")
seed         <- as.integer(arg(4, "20261207"))
output_file  <- arg(5, "ergm_pwid_catalog_may212026_hepcep.csv")
stopifnot(!is.na(seed), normalizePath(output_file, mustWork = FALSE) !=
            normalizePath(catalog_file, mustWork = FALSE))

# Conversion constants (decision 27) --------------------------------------------------------
CAT_I   <- "3x/week or less"
CAT_II  <- ">3 to 6x/week"
CAT_III <- "once or twice a day"
CAT_IV  <- "more than twice a day"
CATEGORIES <- c(CAT_I, CAT_II, CAT_III, CAT_IV)
VALUE_I   <- 2 / 7
VALUE_II  <- 5 / 7
P_TWO_III <- 0.8
K_IV      <- c(3:10, 12, 13, 14, 15, 20)
W_IV      <- c(51, 36, 32, 32, 14, 13, 2, 6, 3, 2, 3, 3, 3)
ALPHA     <- 0.01

EXPECTED_COLUMNS <- c("Age", "Age_Started", "Gender", "Race", "Syringe_source", "Zip", "HCV",
                      "Drug_in_degree", "Drug_out_degree", "Daily_injection_intensity",
                      "Fraction_recept_sharing", "vertex.names")
ACCEPTED <- list(
  Gender = c("Male", "Female"),
  Race = c("NHWhite", "NHBlack", "Hispanic", "Other"),
  Syringe_source = c("HR", "nonHR"),
  HCV = c("susceptible", "exposed", "infectiousacute", "recovered", "cured", "chronic")
)

failures <- character(0)
check <- function(ok, what) {
  cat(sprintf("  [%s] %s\n", if (isTRUE(ok)) "pass" else "FAIL", what))
  if (!isTRUE(ok)) failures <<- c(failures, what)
}
stop_on_failures <- function(stage) {
  if (length(failures) > 0)
    stop(sprintf("%s: %d check(s) failed: %s", stage, length(failures),
                 paste(failures, collapse = "; ")), call. = FALSE)
}
num <- function(x) as.numeric(x)
is_number <- function(x) !is.na(suppressWarnings(as.numeric(x)))

# Input ------------------------------------------------------------------------------------
cat("Input catalog:", catalog_file, "\n")
cat("Input edges:  ", edges_file, "\n")
cat("Zones:        ", zones_file, "\n")
cat("Seed:         ", seed, "\n\n")

d <- fread(catalog_file, colClasses = "character", na.strings = NULL)
z <- fread(zones_file, colClasses = "character")
edge_lines <- readLines(edges_file)
n <- nrow(d)

# Edge list: header V1,V2, then one row per source vertex followed by its target vertices
edge_rows <- strsplit(edge_lines[-1], ",", fixed = TRUE)
edges <- rbindlist(lapply(edge_rows, function(x)
  data.table(V1 = as.integer(x[1]), V2 = as.integer(x[-1]))))

# Step 1: file checks ----------------------------------------------------------------------
cat("Step 1: file checks\n")
check(identical(names(d)[seq_along(EXPECTED_COLUMNS)], EXPECTED_COLUMNS),
      "first 12 columns as expected (CNEP+ order plus vertex.names)")
check(!"Daily_injection_frequency" %in% names(d), "no Daily_injection_frequency column in input")
check(all(vapply(d, function(x) all(!is.na(x) & nzchar(x)), logical(1))),
      "no missing or empty cells")
check(!any(vapply(d, function(x) any(grepl("[,\"]", x)), logical(1))),
      "no comma or quote in any cell")
check(all(is_number(d$vertex.names)) && all(num(d$vertex.names) == seq_len(n)),
      "vertex.names equal to the row index")
check(all(d$Zip %in% z$Zipcode), "every Zip in zones.csv (Zipcode)")
for (v in names(ACCEPTED))
  check(all(d[[v]] %in% ACCEPTED[[v]]), sprintf("%s within accepted values", v))
for (v in c("Age", "Age_Started", "Drug_in_degree", "Drug_out_degree", "Fraction_recept_sharing"))
  check(all(is_number(d[[v]])), sprintf("%s numeric", v))
check(all(num(d$Age) == round(num(d$Age))) && all(num(d$Age_Started) == round(num(d$Age_Started))),
      "Age and Age_Started whole numbers (D39)")
check(all(num(d$Fraction_recept_sharing) >= 0 & num(d$Fraction_recept_sharing) <= 1),
      "Fraction_recept_sharing within [0, 1]")
check(all(d$Daily_injection_intensity %in% CATEGORIES),
      "Daily_injection_intensity holds only the four frequency categories")
check(identical(edge_lines[1], "V1,V2"), "edge list header V1,V2")
check(!anyDuplicated(vapply(edge_rows, `[`, "", 1)), "one edge-list row per source vertex")
check(!anyNA(edges$V1) && !anyNA(edges$V2), "edge list ids are integers")
check(edges[V1 == V2, .N] == 0, "no self-loops")
check(!anyDuplicated(edges), "no duplicate edges")
check(all(edges$V1 %in% seq_len(n)) && all(edges$V2 %in% seq_len(n)), "every edge vertex in the catalog")
cat(sprintf("  catalog rows %d, edge-list rows %d, edges %d\n", n, length(edge_rows), nrow(edges)))
stop_on_failures("Step 1")

age_in <- num(d$Age)
age_started_in <- num(d$Age_Started)
category <- d$Daily_injection_intensity

summarise_age <- function(age, age_started) {
  career <- age - age_started
  data.table(min_age = min(age), mean_age = mean(age), max_age = max(age),
             mean_age_started = mean(age_started),
             min_career = min(career), mean_career = mean(career),
             career_lt_0 = sum(career < 0), early_career_lt_5 = sum(career < 5))
}

RNGkind("Mersenne-Twister", "Inversion", "Rejection")
set.seed(seed)

# Step 2: Age_Started = Age where Age < Age_Started ----------------------------------------
fix_rows <- which(age_in < age_started_in)
cat(sprintf("\nStep 2: %d rows with Age < Age_Started; Age_Started set to Age\n", length(fix_rows)))
age_started_out <- age_started_in
age_started_out[fix_rows] <- age_in[fix_rows]

# Step 3: Age + U(0, 1) --------------------------------------------------------------------
cat("Step 3: Age = Age + U(0, 1), one draw per row\n")
age_out <- age_in + runif(n)

# Step 4: injection intensity --------------------------------------------------------------
cat("Step 4: Daily_injection_intensity from the frequency category\n")
intensity <- rep(NA_real_, n)
intensity[category == CAT_I]  <- VALUE_I
intensity[category == CAT_II] <- VALUE_II
idx_iii <- which(category == CAT_III)
intensity[idx_iii] <- ifelse(runif(length(idx_iii)) < P_TWO_III, 2, 1)
idx_iv <- which(category == CAT_IV)
intensity[idx_iv] <- K_IV[sample.int(length(K_IV), length(idx_iv), replace = TRUE, prob = W_IV)]
stopifnot(!anyNA(intensity))

# Output -----------------------------------------------------------------------------------
# Age with 8 decimals, as in the CNEP+ catalog; intensity with 17 significant digits so that
# 2/7 and 5/7 are read back exactly; Age_Started as a whole number.
out <- copy(d)
out[, Age := sprintf("%.8f", age_out)]
out[, Age_Started := sprintf("%d", as.integer(age_started_out))]
out[, Daily_injection_intensity := sprintf("%.17g", intensity)]
out[, Daily_injection_frequency := category]
fwrite(out, output_file, quote = FALSE, eol = "\n")

# Step 5: report and output checks ---------------------------------------------------------
cat("\nStep 5: report\n")
r <- fread(output_file, colClasses = list(character = "Daily_injection_frequency"))

cat("\nPer category (output file)\n")
print(r[, .(N = .N, frac = .N / nrow(r), mean_intensity = mean(Daily_injection_intensity),
            min = min(Daily_injection_intensity), max = max(Daily_injection_intensity)),
        by = .(category = Daily_injection_frequency)][match(CATEGORIES, category)])
cat(sprintf("Population mean intensity %.4f\n", mean(r$Daily_injection_intensity)))
cat("\nCategory III values\n"); print(table(r[Daily_injection_frequency == CAT_III, Daily_injection_intensity]))
iv_table <- table(factor(r[Daily_injection_frequency == CAT_IV, Daily_injection_intensity], levels = K_IV))
cat("\nCategory IV values (count, expected)\n")
print(rbind(count = as.vector(iv_table),
            expected = round(W_IV / sum(W_IV) * sum(iv_table), 1)) |> `colnames<-`(K_IV))

cat("\nAges and careers before (input) and after (output)\n")
print(rbind(cbind(file = "input", summarise_age(age_in, age_started_in)),
            cbind(file = "output", summarise_age(r$Age, r$Age_Started))))

cat("\nOutput checks\n")
n_iii <- r[Daily_injection_frequency == CAT_III, .N]
n_two <- r[Daily_injection_frequency == CAT_III & Daily_injection_intensity == 2, .N]
p_binom <- binom.test(n_two, n_iii, P_TWO_III)$p.value
p_chisq <- chisq.test(as.vector(iv_table), p = W_IV / sum(W_IV))$p.value
check(identical(names(r), c(names(d), "Daily_injection_frequency")),
      "output columns: input columns, then Daily_injection_frequency")
check(nrow(r) == n, "output row count equal to input")
check(all(r$Daily_injection_frequency == category), "Daily_injection_frequency equal to the input category")
check(all(r[Daily_injection_frequency == CAT_I, Daily_injection_intensity] == 2 / 7),
      "category I exactly 2/7")
check(all(r[Daily_injection_frequency == CAT_II, Daily_injection_intensity] == 5 / 7),
      "category II exactly 5/7")
check(all(r[Daily_injection_frequency == CAT_III, Daily_injection_intensity] %in% c(1, 2)),
      "category III values in {1, 2}")
check(all(r[Daily_injection_frequency == CAT_IV, Daily_injection_intensity] %in% K_IV),
      "category IV values in the Alter-Ego support")
check(p_binom >= ALPHA, sprintf("category III fraction of 2 = %.4f (n = %d), binomial test against 0.8, p = %.3f",
                                n_two / n_iii, n_iii, p_binom))
check(p_chisq >= ALPHA, sprintf("category IV frequency table, chi-square test against the weights, p = %.3f",
                                p_chisq))
check(all(r$Age >= r$Age_Started), "no row with Age < Age_Started")
check(all(r$Age >= age_in & r$Age < age_in + 1), "Age within [input Age, input Age + 1)")
check(all(r$Age_Started == age_started_out), "Age_Started as in step 2")
unchanged <- setdiff(names(d), c("Age", "Age_Started", "Daily_injection_intensity"))
r_text <- fread(output_file, colClasses = "character", na.strings = NULL)
check(all(vapply(unchanged, function(v) identical(r_text[[v]], d[[v]]), logical(1))),
      "other columns identical to the input as text")
stop_on_failures("Step 5")

cat("\nProvenance\n")
for (f in c(catalog_file, edges_file, zones_file, output_file))
  cat(sprintf("  sha256 %s  %s\n", digest(file = f, algo = "sha256"), f))
cat(sprintf("  seed %d; %s; data.table %s; RNG %s\n", seed, R.version.string,
            packageVersion("data.table"), paste(RNGkind(), collapse = "/")))
cat("\nDone:", output_file, "\n")
