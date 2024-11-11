<?php
namespace CachetHQ\Cachet\Models\Traits;

use Illuminate\Database\Eloquent\Builder;

trait SearchableTrait
{
    public function scopeSearch(Builder $query, array $search = [])
    {
        if (empty($search)) {
            return $query;
        }

        foreach ($search as $key => $value) {
            if (!in_array($key, $this->searchable)) {
                continue;
            }

            // Use parameterized query or query binding to prevent SQL injection.
            $query->where($key, 'LIKE', '%'.$value.'%');
        }

        return $query;
    }
}
