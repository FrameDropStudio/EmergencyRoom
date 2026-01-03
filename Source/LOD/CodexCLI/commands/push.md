---
description: Add all changes, commit, and push to main branch
---

# Push Workflow

**Argument:** `$ARGUMENTS`

## Detect argument type

1. **If argument looks like a commit message** (contains spaces, starts with verb like "fix", "add", "update", etc.):
   - Go directly to Step 3 (Git operations) using the argument as commit message

2. **If argument looks like a spec name** (no spaces, matches a file in `specs/`):
   - Go to Step 1 (Refine spec)

3. **If no argument provided:**
   - Ask user for a commit message, then go to Step 3

---

## Step 1: Refine the spec (only if spec name provided)

Read `specs/$ARGUMENTS.md` and rewrite it to describe only the final state.

### What to REMOVE:

1. **Transition language** ("Remove X", "Delete Y", "No longer does X")
2. **Changelog section**
3. **Rejected Approaches section**
4. **[CHALLENGER] prefixes** - integrate content, remove marker
5. **"Action" column in Affected Files** - just list the files
6. **Blocker section** - if empty
7. **Implementation Steps**

### What to KEEP (clean up):

1. **Description** - rewrite as "what it does" not "what changed"
2. **Goals/Non-Goals** - remove transition language
3. **User Stories** - as-is
4. **Technical Design** - Data Structures and key decisions
5. **Edge Cases**
6. **Acceptance Criteria** - mark all [x]
7. **Testing Strategy**

### Set status to `IMPLEMENTED`

---

## Step 2: Cleanup unused code

Before committing, check for and remove unused code:

1. **Check diagnostics** for unused variable/function warnings
2. **Search for functions** added during implementation that aren't called from UI:
   - Grep for function names in `scenes/` directory
   - If not found, the function may be unused - verify and remove
3. **Remove dead code**:
   - Unused helper functions in GameController
   - Unused variables
   - Commented-out code blocks

---

## Step 3: Generate commit message (only if spec name provided)

Based on the refined spec:
- Format: `feat: <short description of what the feature does>`
- Under 72 chars
- Describe what it does, not how it was built

---

## Step 4: Git operations

1. `git add .`
2. `git commit -m "<commit message>"`
3. `git push origin main`
