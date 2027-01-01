# GitHub Pages live WebPlayer backup — 2027-01-01

Purpose: preserve the exact standalone HTML source used by the current GitHub Pages deployment before publishing the next WebPlayer test build.

## Verified live deployment source
- Repository: `d5vnphr62h-lang/moog55`
- Default branch commit: `57f751e243279c70ab8019894f67b6fb1c527db6`
- Pages workflow run: [52871694332](https://github.com/d5vnphr62h-lang/moog55/actions/runs/52871694332)
- Workflow: Deploy M55 Pocket to GitHub Pages
- Run result: success (build and deploy jobs both completed successfully)
- Deployment workflow copies `dist/m55-pocket.html` to `_site/index.html`.

## Preserved file
- Original path: `dist/m55-pocket.html`
- Backup path: `backups/pages-live-before-test-2027-01-01/m55-pocket.html`
- Git blob SHA-1 (both original and backup): `08579e591f99c3ef95b0378c245c1a0ccad34e34`
- Size: 284,622 UTF-8 characters
- Verification: fetched both files independently from GitHub; blob SHA and complete text content match exactly.

## Recovery
To restore the previous Pages player, restore the backup file to `dist/m55-pocket.html` on `main` and push a commit. The existing `.github/workflows/pages.yml` workflow will rebuild and deploy it. Do not delete this backup branch or file until the replacement has been accepted.

## Backup branch
`backup/pages-live-before-test-2027-01-01`

This backup is a repository-level copy. It does not modify the live Pages deployment.
