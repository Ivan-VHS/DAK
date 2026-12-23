"""Command-line entry point for the DAK delivery downloader."""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

from dak.delivery import (
    DeliveryError,
    describe_products,
    download_asset,
    fetch_releases,
    find_release_assets,
    load_catalog,
    product_by_id,
)


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="dak-download",
        description="Discover and download published DAK / DAK ANTHEM artifacts with SHA-256 verification.",
    )
    parser.add_argument("--catalog", type=Path, help="override the checked-in download catalog")
    commands = parser.add_subparsers(dest="command", required=True)
    listing = commands.add_parser("list", help="show currently published downloads")
    listing.add_argument("--include-prereleases", action="store_true")
    listing.add_argument("--json", action="store_true", help="emit machine-readable JSON")
    download = commands.add_parser("download", help="download and verify one published release asset")
    download.add_argument("product_id", help="product id from the download catalog")
    download.add_argument("--output", type=Path, default=Path("downloads"))
    download.add_argument("--include-prereleases", action="store_true")
    download.add_argument("--allow-unverified", action="store_true", help="allow a publisher asset without a SHA-256 digest")
    download.add_argument("--force", action="store_true", help="replace an existing file after a successful verification")
    return parser


def main(argv: list[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    try:
        catalog = load_catalog(args.catalog)
        if args.command == "list":
            releases = fetch_releases(catalog=catalog)
            rows = describe_products(releases, include_prereleases=args.include_prereleases, catalog=catalog)
            if args.json:
                print(json.dumps(rows, ensure_ascii=False, indent=2, sort_keys=True))
            else:
                for row in rows:
                    print(f"{row['id']}: {row['availability']}")
                    if row.get("release_tag"):
                        print(f"  {row['release_tag']} / {row['asset']} / SHA-256: {'publisher digest' if row['digest_verified'] else 'not provided'}")
                    print(f"  {row['notice']}")
            return 0

        product = product_by_id(args.product_id, catalog)
        if product["delivery"] == "hosted-pwa":
            print("DAK ANTHEM PWA is a hosted web app, not a release archive. Publish mobile-dak/ over HTTPS and open it in a supported browser.")
            return 0
        if product["delivery"] == "disabled-until-qualified-device":
            raise DeliveryError(product["notice"])
        releases = fetch_releases(catalog=catalog)
        candidates = find_release_assets(
            releases, args.product_id,
            include_prereleases=args.include_prereleases,
            catalog=catalog,
        )
        if not candidates:
            raise DeliveryError(f"no compatible published asset is available for {args.product_id}")
        selected = candidates[0]
        path = download_asset(
            selected,
            args.output,
            allow_unverified=args.allow_unverified,
            force=args.force,
            catalog=catalog,
        )
        print(f"Downloaded and verified: {path}")
        print(f"Release: {selected.release_tag}")
        print(f"SHA-256: {selected.digest or 'publisher digest unavailable; local transfer only'}")
        print(f"Notice: {product['notice']}")
        return 0
    except DeliveryError as error:
        print(f"dak-download: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
