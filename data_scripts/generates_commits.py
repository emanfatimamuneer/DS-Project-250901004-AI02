import csv, random, sys  # making csv file 
                         #with random commits for testing

n = int(sys.argv[1]) if len(sys.argv) > 1 else 100000
out = sys.argv[2] if len(sys.argv) > 2 else "data/commits_100k.csv"
random.seed(42)

authors = [f"dev{i}" for i in range(1, 51)]
branches = ["main", "dev", "feature-a", "feature-b", "hotfix"]
t = 1_600_000_000
prev = ""
with open(out, "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["key", "timestamp", "id", "author", "branch", "parent_id", "files_changed"])
    for i in range(n):
        t += random.randint(1, 600)
        cid = "%016x" % random.getrandbits(64)
        w.writerow([t * 1000 + (i % 1000), t, cid, random.choice(authors),
                    random.choice(branches), prev, random.randint(1, 30)])
        prev = cid
print("written", n, "rows to", out)

##The script performs six main tasks:
##1. Accepts user input
   
##   Determines how many commits to generate and where to save the CSV file. By default, it generates 100,000 commits.
##2. Creates sample data
   
  ## Creates 50 developers and 5 branches. These are randomly assigned to commits.
##3. Generates commit information
   
##   For every commit, it generates:
##   - A unique numerical key.
 ##  - A timestamp.
 ##  - A random hexadecimal commit ID.
 ##  - An author name.
   ##- A branch name.
  ## - A branch name.
 ##  - A parent commit ID.
  ## - A random number of changed files.
##4. Maintains commit history
 ##  
 ##  Uses prev = cid to connect each new commit with the previously generated commit through its parent_id.
##5. Stores everything in CSV
   
 ##  Writes all generated commit records into a CSV file with seven columns matching your C++ Commit structure.
##6. Displays confirmation
   
##   Prints the number of records generated and the output file location.